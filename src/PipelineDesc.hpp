#pragma once
#ifndef PIPELINEDESC_HPP
#define PIPELINEDESC_HPP

#include <stdint.h>
#include <cctype>
#include <cstdio>
#include <csignal>
#include <string>
#include <string_view>
#include <vector>
#include <memory>

#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>

#include "CommandDesc.hpp"

namespace a4sh {

    // 非同期実行されたパイプラインの状態を管理する構造体
    struct PipelineResult {
        std::vector<pid_t> pids;
        std::vector<int> statuses; // 各コマンドの終了ステータス

        // すべての子プロセスの終了を同期的に待機し、ステータスを回収する
        void wait() {
            statuses.resize(pids.size(), -1);
            for (size_t i = 0; i < pids.size(); ++i) {
                if (pids[i] > 0 && statuses[i] == -1) { // 未回収のものだけ処理
                    int status = 0;
                    waitpid(pids[i], &status, 0);
                    // WIFEXITED等で正常終了か判定可能だが、ここでは生値を保持
                    statuses[i] = status;
                }
            }
        }

        // 安全にすべてのプロセスを回収・クリーンアップする関数
        void cleanup_and_wait(bool force_kill = false) {
            statuses.resize(pids.size(), -1);

            // 強制終了の要求があれば、まずシグナルを送る
            if (force_kill) {
                for (pid_t pid : pids) {
                    if (pid > 0) {
                        kill(pid, SIGKILL); // 確実に即時停止させる
                    }
                }
            }

            // ゾンビプロセス化を防ぐため、必ずすべてのPIDをwaitする
            for (size_t i = 0; i < pids.size(); ++i) {
                if (pids[i] > 0 && statuses[i] == -1) { // 未回収のものだけ処理
                    int status = 0;
                    waitpid(pids[i], &status, 0);
                    statuses[i] = status;
                }
            }
        }

        // 指定したインデックスより後ろのコマンド（後続）をすべてキルする
        void kill_subsequent(size_t error_index) {
            for (size_t i = error_index + 1; i < pids.size(); ++i) {
                if (pids[i] > 0) {
                    // まだ動いている後続プロセスに SIGKILL を送る
                    kill(pids[i], SIGKILL);
                }
            }
        }

        // 残っているすべてのプロセスを回収する
        void wait_all() {
            statuses.resize(pids.size(), -1);
            for (size_t i = 0; i < pids.size(); ++i) {
                if (pids[i] > 0 && statuses[i] == -1) { // 未回収のものだけ処理
                    int status = 0;
                    // すでに終了しているか、キルされたプロセスのステータスを回収
                    waitpid(pids[i], &status, 0);
                    statuses[i] = status;
                }
            }
        }

        void wait_all2() {
            statuses.resize(pids.size(), -1);
            size_t num_commands = this->statuses.size();
            // 正常終了・異常中断に関わらず、残ったプロセスを「同期的（ブロッキング）」に回収する
            for (size_t i = 0; i < num_commands; ++i) {
                // 監視ループ内でまだ確定していなかったものだけを、しっかり待つ
                if (this->statuses[i] == -1 || this->statuses[i] == 0) {
                    int status = 0;
                    // WNOHANGではなく「0」を渡して、OSのステータス確定を確実に待つ
                    pid_t waited_pid = waitpid(this->pids[i], &status, 0);
                    if (waited_pid > 0) {
                        this->statuses[i] = status; // ここで生の256（0x0100）などが確実に保存される
                    }
                }
            }
        }
    };


#undef PIPE
#if 0
#define PIPE(fds) pipe(fds)
#else
#define PIPE(fds) pipe2(fds, O_CLOEXEC)
#endif

    // パイプラインを表すノード (ls | grep abc)
    struct PipelineDesc : public CommandBase {
        // パイプで繋がれたコマンドを順番に保持する
        std::vector<std::shared_ptr<CommandDesc>> commands;
        // PipelineDesc(std::vector<std::shared_ptr<CommandDesc>> cmds) : commands(std::move(cmds)) {}

        std::shared_ptr<CommandDesc> getLastCommand() {
            if (this->commands.empty()) return nullptr;
            return this->commands.back();
        }

        int execute_sync(void) const {
            int status = -1;
            if (this->commands.empty()) return status;

            size_t num_commands = this->commands.size();
            std::vector<pid_t> pids(num_commands);

            // 前のコマンドからの入力を保持するファイルディスクリプタ
            // 最初のコマンドはパイプライン外部（元のstdin）から読み込む
            int in_fd = STDIN_FILENO;

            for (size_t i = 0; i < num_commands; ++i) {
                int pipe_fds[2];

                // 最後のコマンド以外は、次のコマンドへ繋ぐためのパイプを作成
                if (i < num_commands - 1) {
                    status = PIPE(pipe_fds);
                    if (status < 0) {
                        perror("pipe");
                        return status;
                    }
                }

                pid_t pid = fork();
                if (pid < 0) {
                    perror("fork");
                    return pid;
                }

                if (pid == 0) {
                    // --- 子プロセス ---

                    // 1. 標準入力を前のパイプの読み込み口に切り替える
                    if (in_fd != STDIN_FILENO) {
                        dup2(in_fd, STDIN_FILENO);
                        close(in_fd);
                    }

                    // 2. 標準出力を現在のパイプの書き込み口に切り替える（最後のコマンド以外）
                    if (i < num_commands - 1) {
                        close(pipe_fds[0]); // 子プロセス側では読み込み口は使わない
                        dup2(pipe_fds[1], STDOUT_FILENO);
                        close(pipe_fds[1]);
                    }

                    // execvpに渡すために std::vector<std::string> を char* の配列に変換
                    const auto& args = this->commands[i]->argv;
                    std::vector<char*> c_argv;
                    c_argv.reserve(args.size() + 1);
                    for (const auto& arg : args) {
                        c_argv.push_back(const_cast<char*>(arg.c_str()));
                    }
                    c_argv.push_back(nullptr); // 終端は必ずnullptrにする

                    // コマンドの実行
                    execvp(c_argv[0], c_argv.data());

                    // execvpが失敗した場合のみここに来る
                    perror("execvp");
                    exit(EXIT_FAILURE);
                } else {
                    // --- 親プロセス ---
                    pids[i] = pid;

                    // 親プロセス側で使い終わった古い入力FDを閉じる
                    if (in_fd != STDIN_FILENO) {
                        close(in_fd);
                    }

                    // 次のコマンドのために、現在のパイプの読み込み口を保存して書き込み口を閉じる
                    if (i < num_commands - 1) {
                        close(pipe_fds[1]); // 親プロセスは書き込まない
                        in_fd = pipe_fds[0]; // 次のループでこの読み込み口を子プロセスのstdinにする
                    }
                }
            }

            // すべての子プロセスの終了を待機
            status = 1;
            for (pid_t pid : pids) {
                waitpid(pid, &status, 0);
            }
            return status;
        }

        // 拡張版パイプライン実行関数（非同期実行のため、すぐにResultを返す）
        PipelineResult execute_async(bool redirect_stderr = false) const {
            PipelineResult result;
            if (this->commands.empty()) return result;

            size_t num_commands = this->commands.size();
            result.pids.resize(num_commands, -1);

            int in_fd = STDIN_FILENO;

            for (size_t i = 0; i < num_commands; ++i) {
                int pipe_fds[2] = {-1, -1};

                if (i < num_commands - 1) {
                    // 注意: 本格的なシステムでは pipe2(pipe_fds, O_CLOEXEC) の使用を推奨
                    if (PIPE(pipe_fds) < 0) {
                        perror("pipe");
                        if (in_fd != STDIN_FILENO) close(in_fd);
                        return result;
                    }
                }

                pid_t pid = fork();
                if (pid < 0) {
                    perror("fork");
                    if (in_fd != STDIN_FILENO) close(in_fd);
                    if (pipe_fds[0] != -1) { close(pipe_fds[0]); close(pipe_fds[1]); }
                    return result;
                }

                if (pid == 0) {
                    // --- 子プロセス ---

                    // 1. 標準入力を切り替え
                    if (in_fd != STDIN_FILENO) {
                        dup2(in_fd, STDIN_FILENO);
                        close(in_fd);
                    }

                    // 2. 標準出力（および必要なら標準エラー出力）を切り替え
                    if (i < num_commands - 1) {
                        close(pipe_fds[0]); // 子は読み込み口を使わないので即クローズ

                        dup2(pipe_fds[1], STDOUT_FILENO);

                        // 【拡張】2>&1 の再現: stderr も pipe の書き込み口へ複製
                        if (redirect_stderr) {
                            dup2(pipe_fds[1], STDERR_FILENO);
                        }

                        close(pipe_fds[1]);
                    }

                    // argvの構築
                    const auto& args = this->commands[i]->argv;
                    std::vector<char*> c_argv;
                    c_argv.reserve(args.size() + 1);
                    for (const auto& arg : args) {
                        c_argv.push_back(const_cast<char*>(arg.c_str()));
                    }
                    c_argv.push_back(nullptr);

                    execvp(c_argv[0], c_argv.data());
                    perror("execvp");
                    exit(EXIT_FAILURE);
                } else {
                    // --- 親プロセス ---
                    result.pids[i] = pid;

                    // 前のループから引き継いだ入力FDを閉じる（もう子に渡したため不要）
                    if (in_fd != STDIN_FILENO) {
                        close(in_fd);
                    }

                    if (i < num_commands - 1) {
                        // 【最重要】現在のパイプの書き込み口を即座に閉じる
                        // これを忘れると、次のコマンドがEOFを検知できずハングします
                        close(pipe_fds[1]);

                        // 読み込み口を次のコマンドの入力用としてキープ
                        in_fd = pipe_fds[0];
                    }
                }
            }

            return result;
        }

        enum class OutputMode {
            DEFAULT,            // 標準出力をそのまま画面（コンソール）に出す
            OUTPUT_FILE,        // ファイルに直接リダイレクトする（> file）
            CAPTURE_AND_TEE     // リアルタイムにキャプチャして、画面表示とファイル保存を両方行う（tee）
        };

        // 拡張版パイプライン実行関数
        PipelineResult execute_advanced(
                OutputMode mode = OutputMode::DEFAULT,
                const std::string& filepath = "",
                bool redirect_stderr = false) const
        {
            PipelineResult result;
            if (this->commands.empty()) return result;

            size_t num_commands = this->commands.size();
            result.pids.resize(num_commands, -1);

            int in_fd = STDIN_FILENO;
            int out_file_fd = -1; // OUTPUT_FILE モード用
            int tee_pipe_fds[2] = {-1, -1}; // CAPTURE_AND_TEE モード用

            // 事前準備: OUTPUT_FILE の場合はファイルを開いておく
            if (mode == OutputMode::OUTPUT_FILE && !filepath.empty()) {
                out_file_fd = open(filepath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (out_file_fd < 0) {
                    perror("open output file");
                    return result;
                }
            }
            // 事前準備: CAPTURE_AND_TEE の場合は親と繋ぐ最後のパイプを作成
            else if (mode == OutputMode::CAPTURE_AND_TEE) {
                if (PIPE(tee_pipe_fds) < 0) {
                    perror("pipe for tee");
                    if (out_file_fd >= 0) close(out_file_fd);
                    return result;
                }
            }

            for (size_t i = 0; i < num_commands; ++i) {
                int pipe_fds[2] = {-1, -1};
                bool is_last = (i == num_commands - 1);

                // 最後のコマンド以外は、中間パイプを作成
                if (!is_last) {
                    if (PIPE(pipe_fds) < 0) {
                        perror("pipe");
                        // エラー処理（既存のFDをクローズして離脱）
                        if (in_fd != STDIN_FILENO) close(in_fd);
                        if (out_file_fd >= 0) close(out_file_fd);
                        if (tee_pipe_fds[0] >= 0) { close(tee_pipe_fds[0]); close(tee_pipe_fds[1]); }
                        return result;
                    }
                }

                pid_t pid = fork();
                if (pid < 0) {
                    perror("fork");
                    if (in_fd != STDIN_FILENO) close(in_fd);
                    if (pipe_fds[0] >= 0) { close(pipe_fds[0]); close(pipe_fds[1]); }
                    if (out_file_fd >= 0) close(out_file_fd);
                    if (tee_pipe_fds[0] >= 0) { close(tee_pipe_fds[0]); close(tee_pipe_fds[1]); }
                    return result;
                }

                if (pid == 0) {
                    // --- 子プロセス ---

                    // 1. 入力の切り替え
                    if (in_fd != STDIN_FILENO) {
                        dup2(in_fd, STDIN_FILENO);
                        close(in_fd);
                    }

                    // 2. 出力の切り替え
                    if (!is_last) {
                        // 中間コマンド: 次のパイプへ
                        close(pipe_fds[0]);
                        dup2(pipe_fds[1], STDOUT_FILENO);
                        if (redirect_stderr) dup2(pipe_fds[1], STDERR_FILENO);
                        close(pipe_fds[1]);
                    } else {
                        // 最後のコマンド: モードに応じて分岐
                        if (mode == OutputMode::OUTPUT_FILE && out_file_fd >= 0) {
                            dup2(out_file_fd, STDOUT_FILENO);
                            if (redirect_stderr) dup2(out_file_fd, STDERR_FILENO);
                            close(out_file_fd);
                        }
                        else if (mode == OutputMode::CAPTURE_AND_TEE) {
                            close(tee_pipe_fds[0]); // 読み込み口は使わない
                            dup2(tee_pipe_fds[1], STDOUT_FILENO);
                            if (redirect_stderr) dup2(tee_pipe_fds[1], STDERR_FILENO);
                            close(tee_pipe_fds[1]);
                        }
                    }

                    // argv構築と実行
                    const auto& args = this->commands[i]->argv;
                    std::vector<char*> c_argv;
                    for (const auto& arg : args) c_argv.push_back(const_cast<char*>(arg.c_str()));
                    c_argv.push_back(nullptr);

                    execvp(c_argv[0], c_argv.data());
                    perror("execvp");
                    exit(EXIT_FAILURE);
                } else {
                    // --- 親プロセス ---
                    result.pids[i] = pid;

                    // 使い終わった入力FDを閉じる
                    if (in_fd != STDIN_FILENO) close(in_fd);

                    if (!is_last) {
                        close(pipe_fds[1]); // 書き込み口を閉じる（超重要）
                        in_fd = pipe_fds[0]; // 次の入力にする
                    } else {
                        // 最後のコマンドをforkし終えたら、親側の不要なFDを整理
                        if (out_file_fd >= 0) close(out_file_fd);
                        if (tee_pipe_fds[1] >= 0) close(tee_pipe_fds[1]); // 親は書き込まないので閉じる
                    }
                }
            }

            // 【拡張】CAPTURE_AND_TEE モードのリアルタイム処理
            if (mode == OutputMode::CAPTURE_AND_TEE && tee_pipe_fds[0] >= 0) {
                std::ofstream out_file(filepath);
                char buffer[4096];
                ssize_t bytes_read;

                // 最後のコマンドからの出力をリアルタイムに読み出すループ
                while ((bytes_read = read(tee_pipe_fds[0], buffer, sizeof(buffer))) > 0) {
                    // 1. 画面（標準出力）に出す
                    std::cout.write(buffer, bytes_read);
                    std::cout.flush();

                    // 2. ファイルに保存する
                    if (out_file.is_open()) {
                        out_file.write(buffer, bytes_read);
                    }
                }
                close(tee_pipe_fds[0]);
            }

            return result;
        }

        // タイムアウト付きのパイプライン実行関数
        PipelineResult execute_timeout(
                const std::string& save_filepath,
                int timeout_ms = -1 // タイムアウト時間をミリ秒で指定
                ) const
        {
            // 【注意点対策】親プロセスがSIGPIPEで巻き添え終了するのを防ぐ
            // 子プロセスが途中で死んでパイプラインが壊れた際の write() エラーを、シグナルではなく
            // read() のエラー（戻り値0や-1）として親プロセスが安全に検知できるようにします。
            std::signal(SIGPIPE, SIG_IGN);

            PipelineResult result;
            if (this->commands.empty()) return result;

            size_t num_commands = this->commands.size();
            result.pids.resize(num_commands, -1);

            int in_fd = STDIN_FILENO;
            int tee_pipe_fds[2] = {-1, -1};

            // 最後の出力を親がキャプチャするためのパイプ
            if (PIPE(tee_pipe_fds) < 0) {
                perror("pipe");
                return result;
            }

            for (size_t i = 0; i < num_commands; ++i) {
                int pipe_fds[2] = {-1, -1};
                bool is_last = (i == num_commands - 1);

                // 最後のコマンド以外は、中間パイプを作成
                if (!is_last) {
                    if (PIPE(pipe_fds) < 0) {
                        perror("pipe");
                        // エラー処理（既存のFDをクローズして離脱）
                        if (in_fd != STDIN_FILENO) close(in_fd);
                        if (tee_pipe_fds[0] >= 0) { close(tee_pipe_fds[0]); close(tee_pipe_fds[1]); }
                        return result;
                    }
                }

                pid_t pid = fork();
                if (pid < 0) {
                    perror("fork");
                    if (in_fd != STDIN_FILENO) close(in_fd);
                    if (pipe_fds[0] >= 0) { close(pipe_fds[0]); close(pipe_fds[1]); }
                    // 配列の要素を明示してクローズする
                    if (tee_pipe_fds[0] >= 0) close(tee_pipe_fds[0]);
                    if (tee_pipe_fds[1] >= 0) close(tee_pipe_fds[1]);
                    return result;
                }

                if (pid == 0) {
                    // --- 子プロセス ---

                    // 1. 入力の切り替え
                    if (in_fd != STDIN_FILENO) {
                        dup2(in_fd, STDIN_FILENO);
                        close(in_fd);
                    }

                    // 2. 出力の切り替え
                    if (!is_last) {
                        // 中間コマンド: 次のパイプへ
                        close(pipe_fds[0]);
                        dup2(pipe_fds[1], STDOUT_FILENO);
                        close(pipe_fds[1]);
                    } else {
                        close(tee_pipe_fds[0]); // 読み込み口は閉じ、書き込み口をstdoutへ
                        dup2(tee_pipe_fds[1], STDOUT_FILENO);
                        close(tee_pipe_fds[1]);
                    }

                    // argv構築と実行
                    const auto& args = this->commands[i]->argv;
                    std::vector<char*> c_argv;
                    for (const auto& arg : args) c_argv.push_back(const_cast<char*>(arg.c_str()));
                    c_argv.push_back(nullptr);

                    execvp(c_argv[0], c_argv.data());
                    perror("execvp");
                    exit(EXIT_FAILURE);
                } else {
                    // --- 親プロセス ---
                    result.pids[i] = pid;

                    // 使い終わった入力FDを閉じる
                    if (in_fd != STDIN_FILENO) close(in_fd);

                    if (!is_last) {
                        close(pipe_fds[1]); // 書き込み口を閉じる（超重要）
                        in_fd = pipe_fds[0]; // 次の入力にする
                    } else {
                        // 最後のコマンドをforkし終えたら、親側の不要なFDを整理
                        if (tee_pipe_fds[1] >= 0) close(tee_pipe_fds[1]); // 親は書き込まないので閉じる
                    }
                }
            }

            // --- 親プロセス側でのタイムアウト監視ループ ---
            std::ofstream out_file(save_filepath);
            int read_fd = tee_pipe_fds[0]; // 最後のコマンドからデータを受けるFD

            struct pollfd pfd;
            pfd.fd = read_fd;
            pfd.events = POLLIN; // 読み込み可能イベントを監視

            char buffer[4096];
            bool is_timeout = false;

            while (true) {
                if (timeout_ms >= 0) {
                    // pollでタイムアウト付きの待機を行う
                    int ret = poll(&pfd, 1, timeout_ms);

                    if (ret < 0) {
                        perror("poll");
                        break;
                    }
                    else if (ret == 0) {
                        // タイムアウト発生（指定時間内に新しいデータが来なかった）
                        EOUT << "\nPipeline timed out (" << timeout_ms << "ms)\n";
                        is_timeout = true;
                        break;
                    }
                }

                // データが届いた、またはパイプが閉じられた場合
                if (pfd.revents & (POLLIN | POLLHUP)) {
                    ssize_t bytes_read = read(read_fd, buffer, sizeof(buffer));

                    if (bytes_read > 0) {
                        // 画面表示とファイル書き込み（tee処理）
                        std::cout.write(buffer, bytes_read);
                        std::cout.flush();
                        if (out_file.is_open()) {
                            out_file.write(buffer, bytes_read);
                        }
                    }
                    else if (bytes_read == 0) {
                        // すべてのデータが出きってパイプが正常にクローズされた (EOF)
                        break;
                    }
                    else {
                        perror("read");
                        break;
                    }
                }
            }

            close(read_fd);

            // 後始末
            if (is_timeout) {
                // タイムアウトした場合は全プロセスを強制終了させてから回収
                result.cleanup_and_wait(true);
            } else {
                // 正常終了時はそのままステータスを回収
                result.cleanup_and_wait(false);
            }

            return result;
        }

        PipelineResult execute_error_abort(const std::string& save_filepath) const {
            std::signal(SIGPIPE, SIG_IGN); // SIGPIPEを無視

            PipelineResult result;
            if (this->commands.empty()) return result;

            size_t num_commands = this->commands.size();
            result.pids.resize(num_commands, -1);
            result.statuses.resize(num_commands, -1);

            int in_fd = STDIN_FILENO;
            int tee_pipe_fds[2] = {-1, -1};

            // 最後の出力を親がキャプチャするためのパイプ
            if (PIPE(tee_pipe_fds) < 0) {
                perror("pipe");
                return result;
            }

            for (size_t i = 0; i < num_commands; ++i) {
                int pipe_fds[2] = {-1, -1};
                bool is_last = (i == num_commands - 1);

                // 最後のコマンド以外は、中間パイプを作成
                if (!is_last) {
                    if (PIPE(pipe_fds) < 0) {
                        perror("pipe");
                        // エラー処理（既存のFDをクローズして離脱）
                        if (in_fd != STDIN_FILENO) close(in_fd);
                        if (tee_pipe_fds[0] >= 0) { close(tee_pipe_fds[0]); close(tee_pipe_fds[1]); }
                        return result;
                    }
                }

                pid_t pid = fork();
                if (pid < 0) {
                    perror("fork");
                    if (in_fd != STDIN_FILENO) close(in_fd);
                    if (pipe_fds[0] >= 0) { close(pipe_fds[0]); close(pipe_fds[1]); }
                    // 配列の要素を明示してクローズする
                    if (tee_pipe_fds[0] >= 0) close(tee_pipe_fds[0]);
                    if (tee_pipe_fds[1] >= 0) close(tee_pipe_fds[1]);
                    return result;
                }

                if (pid == 0) {
                    // --- 子プロセス ---

                    // 1. 入力の切り替え
                    if (in_fd != STDIN_FILENO) {
                        dup2(in_fd, STDIN_FILENO);
                        close(in_fd);
                    }

                    // 2. 出力の切り替え
                    if (!is_last) {
                        // 中間コマンド: 次のパイプへ
                        close(pipe_fds[0]);
                        dup2(pipe_fds[1], STDOUT_FILENO);
                        close(pipe_fds[1]);
                    } else {
                        close(tee_pipe_fds[0]); // 読み込み口は閉じ、書き込み口をstdoutへ
                        dup2(tee_pipe_fds[1], STDOUT_FILENO);
                        close(tee_pipe_fds[1]);
                    }

                    // argv構築と実行
                    const auto& args = this->commands[i]->argv;
                    std::vector<char*> c_argv;
                    for (const auto& arg : args) c_argv.push_back(const_cast<char*>(arg.c_str()));
                    c_argv.push_back(nullptr);

                    execvp(c_argv[0], c_argv.data());
                    perror("execvp");
                    exit(EXIT_FAILURE);
                } else {
                    // --- 親プロセス ---
                    result.pids[i] = pid;

                    // 使い終わった入力FDを閉じる
                    if (in_fd != STDIN_FILENO) close(in_fd);

                    if (!is_last) {
                        close(pipe_fds[1]); // 書き込み口を閉じる（超重要）
                        in_fd = pipe_fds[0]; // 次の入力にする
                    } else {
                        // 最後のコマンドをforkし終えたら、親側の不要なFDを整理
                        if (tee_pipe_fds[1] >= 0) close(tee_pipe_fds[1]); // 親は書き込まないので閉じる
                    }
                }
            }

            // --- 親プロセスの監視ループ ---
            std::ofstream out_file(save_filepath);
            int read_fd = tee_pipe_fds[0]; // 最後のコマンドからデータを受けるFD

            struct pollfd pfd;
            pfd.fd = read_fd;
            pfd.events = POLLIN; // 読み込み可能イベントを監視

            char buffer[4096];
            bool aborted = false;

            while (!aborted) {
                // 子プロセスの非同期チェックのために、pollのタイムアウトを短く（例: 100ms）設定
                int ret = poll(&pfd, 1, 100);

                if (ret < 0) { perror("poll"); break; }

                // 【今回の肝】前段のコマンド群がエラーで死んでいないかチェック
                for (size_t i = 0; i < num_commands; ++i) {
                    // まだステータスが未回収のプロセスのみチェック
                    if (result.statuses[i] == -1) {
                        int status = 0;
                        // WNOHANG を指定することで、プロセスが実行中なら即座に 0 を返す（ブロックしない）
                        pid_t check_pid = waitpid(result.pids[i], &status, WNOHANG);

                        if (check_pid > 0) { // プロセスが終了していた
                            result.statuses[i] = status;

                            // 正常終了（exit 0）以外、またはシグナルで異常死した場合
                            if ((WIFEXITED(status) && WEXITSTATUS(status) != 0) || WIFSIGNALED(status)) {
                                EOUT << "\nCommand[" << i << "] (" << this->commands[i]->argv[0]
                                    << ")  terminated with an error, abort and killing those followings\n";
                                // このコマンドより後ろのプロセスをすべて強制終了
                                result.kill_subsequent(i);
                                aborted = true;
                                break;
                            }
                        }
                    }
                }

                if (aborted) break;

                // パイプからデータが届いた場合の処理
                if (ret > 0 && (pfd.revents & (POLLIN | POLLHUP))) {
                    ssize_t bytes_read = read(read_fd, buffer, sizeof(buffer));
                    if (bytes_read > 0) {
                        std::cout.write(buffer, bytes_read); std::cout.flush();
                        if (out_file.is_open()) out_file.write(buffer, bytes_read);
                    } else if (bytes_read == 0) {
                        // 最後のコマンドまで含めて正常にEOFに達した
                        break;
                    } else {
                        perror("read"); break;
                    }
                }
            }

            close(read_fd);

            // 最後に残ったゾンビプロセスの回収（正常時・中断時どちらでも必須）
    #if 0
            result.wait_all();
    #else
            result.wait_all2();
    #endif
            return result;
        }

        PipelineResult execute_safe(
                const std::string& save_filepath,
                int timeout_ms = -1 // タイムアウト時間をミリ秒で指定
                ) const
        {
            // 【注意点対策】親プロセスがSIGPIPEで巻き添え終了するのを防ぐ
            // 子プロセスが途中で死んでパイプラインが壊れた際の write() エラーを、シグナルではなく
            // read() のエラー（戻り値0や-1）として親プロセスが安全に検知できるようにします。
            std::signal(SIGPIPE, SIG_IGN);

            PipelineResult result;
            if (this->commands.empty()) return result;

            size_t num_commands = this->commands.size();
            result.pids.resize(num_commands, -1);
            result.statuses.resize(num_commands, -1);

            int in_fd = STDIN_FILENO;
            int tee_pipe_fds[2] = {-1, -1};

            // 1. 最後の出力を親がキャプチャするパイプを pipe2 + O_CLOEXEC で作成
            // これにより、万が一この後に別スレッドが fork/exec しても、このFDは漏洩しません
            if (pipe2(tee_pipe_fds, O_CLOEXEC) < 0) {
                perror("pipe2 for tee");
                return result;
            }

            for (size_t i = 0; i < num_commands; ++i) {
                int pipe_fds[2] = {-1, -1};
                bool is_last = (i == num_commands - 1);

                // 最後のコマンド以外は、中間パイプを作成
                if (!is_last) {
                    // 2. 中間パイプもすべて pipe2 + O_CLOEXEC で作成
                    if (pipe2(pipe_fds, O_CLOEXEC) < 0) {
                        perror("pipe2");
                        if (in_fd != STDIN_FILENO) close(in_fd);
                        close(tee_pipe_fds[0]); close(tee_pipe_fds[1]);
                        return result;
                    }
                }

                pid_t pid = fork();
                if (pid < 0) {
                    perror("fork");
                    if (in_fd != STDIN_FILENO) close(in_fd);
                    if (pipe_fds[0] >= 0) { close(pipe_fds[0]); close(pipe_fds[1]); }
                    close(tee_pipe_fds[0]); close(tee_pipe_fds[1]);
                    return result;
                }

                if (pid == 0) {
                    // --- 子プロセス ---

                    // 入力の切り替え
                    if (in_fd != STDIN_FILENO) {
                        // dup2 により STDIN_FILENO の O_CLOEXEC は自動解除されるため、execvp後も有効
                        dup2(in_fd, STDIN_FILENO);
                        close(in_fd);
                    }

                    // 出力の切り替え
                    if (!is_last) {
                        // pipe_fds[0] は不要なので閉じる。pipe_fds[1] を stdout に複製。
                        close(pipe_fds[0]);
                        dup2(pipe_fds[1], STDOUT_FILENO); // STDOUT_FILENO の O_CLOEXEC も自動解除
                        close(pipe_fds[1]);
                    } else {
                        // tee_pipe_fds[0] は不要なので閉じる。tee_pipe_fds[1] を stdout に複製。
                        close(tee_pipe_fds[0]);
                        dup2(tee_pipe_fds[1], STDOUT_FILENO); // 自動解除
                        close(tee_pipe_fds[1]);
                    }

                    // 💡 補足: ここで dup2 されなかった他のすべての pipe2 由来のFDは、
                    // O_CLOEXEC がセットされたままなので、次の execvp() の瞬間にOSが自動でクローズしてくれます。
                    // そのため、子プロセス側で明示的に他のループのFDを閉じる必要がありません（非常に安全）。

                    const auto& args = this->commands[i]->argv;
                    std::vector<char*> c_argv;
                    for (const auto& arg : args) c_argv.push_back(const_cast<char*>(arg.c_str()));
                    c_argv.push_back(nullptr);

                    execvp(c_argv[0], c_argv.data());
                    perror("execvp");
                    exit(EXIT_FAILURE);
                } else {
                    // --- 親プロセス ---
                    result.pids[i] = pid;

                    // 前のループから引き継いだ入力FDを閉じる
                    if (in_fd != STDIN_FILENO) close(in_fd);

                    if (!is_last) {
                        // 【超重要】親プロセス側で書き込み口を明示的に閉じる
                        // O_CLOEXECは「exec時」に閉じるフラグなので、親プロセスがずっと生き続ける場合は
                        // 明示的に close() しないと、いつまでもパイプがEOF（終端）になりません。
                        close(pipe_fds[1]);
                        in_fd = pipe_fds[0]; // 次の入力にする
                    } else {
                        // 最後のコマンドをforkし終えたら、親側の書き込み口を閉じる
                        close(tee_pipe_fds[1]);
                    }
                }
            }

            // --- 親プロセスの監視ループ ---
            std::ofstream out_file(save_filepath);
            int read_fd = tee_pipe_fds[0]; // 親プロセスが読み込む側

            struct pollfd pfd;
            pfd.fd = read_fd;
            pfd.events = POLLIN;

            char buffer[4096];
            bool aborted = false;

            while (!aborted) {
                int ret = poll(&pfd, 1, 100); // 100ms タイムアウトで子プロセスのエラーを監視
                if (ret < 0) { perror("poll"); break; }

                // 子プロセスのエラー死チェック（前述のWNOHANGによる巡回）
                for (size_t i = 0; i < num_commands; ++i) {
                    if (result.statuses[i] == -1) {
                        int status = 0;
                        pid_t check_pid = waitpid(result.pids[i], &status, WNOHANG);
                        if (check_pid > 0) {
                            if ((WIFEXITED(status) && WEXITSTATUS(status) != 0) || WIFSIGNALED(status)) {
                                EOUT << "\nCommand[" << i << "] (" << this->commands[i]->argv[0]
                                    << ")  terminated with an error, abort and killing those followings\n";
                                result.kill_subsequent(i);
                                aborted = true;
                                break;
                            }
                        }
                    }
                }

                if (aborted) break;

                // パイプからデータが届いた場合
                if (ret > 0 && (pfd.revents & (POLLIN | POLLHUP))) {
                    ssize_t bytes_read = read(read_fd, buffer, sizeof(buffer));
                    if (bytes_read > 0) {
                        std::cout.write(buffer, bytes_read); std::cout.flush();
                        if (out_file.is_open()) out_file.write(buffer, bytes_read);
                    } else if (bytes_read == 0) {
                        break; // EOF
                    } else {
                        perror("read"); break;
                    }
                }
            }

            close(read_fd); // 読み込み口のクローズ

            // 前述の解決策：ブロッキング(0)で全プロセスの生の終了ステータス（生値）を確実に回収する
            for (size_t i = 0; i < num_commands; ++i) {
                int status = 0;
                if (waitpid(result.pids[i], &status, 0) > 0) {
                    result.statuses[i] = status; // 生値を100%確実に保存
                }
            }

            return result;
        }

        PipelineResult execute_with_redirects() const {
            PipelineResult result;
            if (this->commands.empty()) return result;

            size_t num_commands = this->commands.size();
            result.pids.resize(num_commands, -1);
            result.statuses.resize(num_commands, -1);

            int in_fd = STDIN_FILENO;

            for (size_t i = 0; i < num_commands; ++i) {
                int pipe_fds[2] = {-1, -1};
                bool is_last = (i == num_commands - 1);

                if (!is_last) {
                    // 前述の通りマルチスレッド安全のため pipe2 + O_CLOEXEC を使用
                    if (pipe2(pipe_fds, O_CLOEXEC) < 0) {
                        perror("pipe2");
                        if (in_fd != STDIN_FILENO) close(in_fd);
                        return result;
                    }
                }

                pid_t pid = fork();
                if (pid < 0) {
                    perror("fork");
                    if (in_fd != STDIN_FILENO) close(in_fd);
                    if (pipe_fds[0] >= 0) { close(pipe_fds[0]); close(pipe_fds[1]); }
                    return result;
                }

                if (pid == 0) {
                    // --- 子プロセス ---

                    // 【ステップ1】 パイプラインとしての標準入出力の結合
                    if (in_fd != STDIN_FILENO) {
                        dup2(in_fd, STDIN_FILENO);
                        close(in_fd);
                    }
                    if (!is_last) {
                        close(pipe_fds[0]); // 読み込み口は使わない
                        dup2(pipe_fds[1], STDOUT_FILENO);
                        close(pipe_fds[1]);
                    }

                    // 【ステップ2】 コマンド固有のリダイレクトを上書き適用
                    // パイプ結合の後に処理するため、例えばパイプの出力をさらにファイルへリダイレクトすることも可能
                    for (const auto& redir : this->commands[i]->redirects) {
                        if (!redir.apply_single_redirect()) {
                            exit(EXIT_FAILURE); // リダイレクト（ファイルオープン等）に失敗したら子プロセスを落とす
                        }
                    }

                    // 引数の構築と実行
                    const auto& args = this->commands[i]->argv;
                    std::vector<char*> c_argv;
                    for (const auto& arg : args) {
                        c_argv.push_back(const_cast<char*>(arg.c_str()));
                    }
                    c_argv.push_back(nullptr);

                    execvp(c_argv[0], c_argv.data());
                    perror("execvp");
                    exit(EXIT_FAILURE);
                } else {
                    // --- 親プロセス ---
                    result.pids[i] = pid;

                    if (in_fd != STDIN_FILENO) close(in_fd);

                    if (!is_last) {
                        close(pipe_fds[1]); // 書き込み口は不要なので閉じる
                        in_fd = pipe_fds[0]; // 次のコマンドの入力にする
                    }
                }
            }

            // --- 同期的なステータス回収（async / advanced ベース） ---
            for (size_t i = 0; i < num_commands; ++i) {
                if (result.pids[i] > 0) {
                    int status = 0;
                    if (waitpid(result.pids[i], &status, 0) > 0) {
                        result.statuses[i] = status;
                    }
                }
            }

            return result;
        }

        PipelineResult execute_with_redirect_abort() const {
            PipelineResult result;
            if (this->commands.empty()) return result;

            size_t num_commands = this->commands.size();
            result.pids.resize(num_commands, -1);
            result.statuses.resize(num_commands, -1);

            int in_fd = STDIN_FILENO;

            for (size_t i = 0; i < num_commands; ++i) {
                // 【最重要】 fork する前に、このコマンドのリダイレクトが正常に開けるかチェック
                std::vector<PreparedRedirect> prepared_redirects;
                if (!(*this->commands[i]).prepare_redirects_in_parent(prepared_redirects)) {
                    // 🔥 リダイレクト失敗！
                    // すでに前段のループで起動してしまった子プロセス（もしあれば）をすべて安全に回収・停止する
                    EOUT << "Aborting pipeline execution due to redirection failure.\n";
                    for (size_t j = 0; j < i; ++j) {
                        if (result.pids[j] > 0) {
                            kill(result.pids[j], SIGKILL); // 起動済みの前段コマンドを強制終了
                            waitpid(result.pids[j], &result.statuses[j], 0);
                        }
                    }
                    if (in_fd != STDIN_FILENO) close(in_fd);

                    // 今回オープンに成功してしまっていた中途半端なFDもここで閉じる
                    for (auto& prep : prepared_redirects) {
                        if (!prep.is_fd_copy && prep.opened_fd >= 0) close(prep.opened_fd);
                    }
                    return result; 
                }

                int pipe_fds[2] = {-1, -1};
                bool is_last = (i == num_commands - 1);

                if (!is_last) {
                    if (pipe2(pipe_fds, O_CLOEXEC) < 0) {
                        perror("pipe2");
                        if (in_fd != STDIN_FILENO) close(in_fd);
                        for (auto& prep : prepared_redirects) { if (!prep.is_fd_copy) close(prep.opened_fd); }
                        return result;
                    }
                }

                pid_t pid = fork();
                if (pid < 0) {
                    perror("fork");
                    if (in_fd != STDIN_FILENO) close(in_fd);
                    if (pipe_fds[0] >= 0) { close(pipe_fds[0]); close(pipe_fds[1]); }
                    for (auto& prep : prepared_redirects) { if (!prep.is_fd_copy) close(prep.opened_fd); }
                    return result;
                }

                if (pid == 0) {
                    // --- 子プロセス ---

                    // 1. パイプライン結合
                    if (in_fd != STDIN_FILENO) {
                        dup2(in_fd, STDIN_FILENO);
                        close(in_fd);
                    }
                    if (!is_last) {
                        close(pipe_fds[0]); // 読み込み口は使わない
                        dup2(pipe_fds[1], STDOUT_FILENO);
                        close(pipe_fds[1]);
                    }

                    // 2. 事前準備されたリダイレクトを適用
                    for (const auto& prep : prepared_redirects) {
                        if (prep.is_fd_copy) {
                            if (prep.is_both) {
                                dup2(prep.opened_fd, STDOUT_FILENO);
                                dup2(prep.opened_fd, STDERR_FILENO);
                            } else {
                                dup2(prep.opened_fd, prep.target_fd);
                            }
                        } else {
                            // 親プロセスが O_CLOEXEC で開いてくれたファイルFDを dup2 する
                            // dup2 した時点で子プロセス側のターゲットFD（0, 1, 2など）の O_CLOEXEC は自動解除される
                            if (prep.is_both) {
                                dup2(prep.opened_fd, STDOUT_FILENO);
                                dup2(prep.opened_fd, STDERR_FILENO);
                            } else {
                                dup2(prep.opened_fd, prep.target_fd);
                            }
                            // 元の opened_fd はもう不要なので閉じる
                            close(prep.opened_fd);
                        }
                    }

                    // 引数の構築と実行
                    const auto& args = this->commands[i]->argv;
                    std::vector<char*> c_argv;
                    for (const auto& arg : args) {
                        c_argv.push_back(const_cast<char*>(arg.c_str()));
                    }
                    c_argv.push_back(nullptr);

                    execvp(c_argv[0], c_argv.data());
                    perror("execvp");
                    exit(EXIT_FAILURE);
                } else {
                    // --- 親プロセス ---
                    result.pids[i] = pid;

                    // 親プロセス側で開いていたファイルFDは、子に引き渡したのでもう不要。閉じる。
                    for (auto& prep : prepared_redirects) {
                        if (!prep.is_fd_copy && prep.opened_fd >= 0) {
                            close(prep.opened_fd);
                        }
                    }

                    if (in_fd != STDIN_FILENO) close(in_fd);
                    if (!is_last) {
                        close(pipe_fds[1]); // 書き込み口は不要なので閉じる
                        in_fd = pipe_fds[0]; // 次のコマンドの入力にする
                    }
                }
            }

            // 全プロセスの同期回収
            for (size_t i = 0; i < num_commands; ++i) {
                if (result.pids[i] > 0) {
                    int status = 0;
                    if (waitpid(result.pids[i], &status, 0) > 0) {
                        result.statuses[i] = status;
                    }
                }
            }

            return result;
        }
    };
#undef PIPE

}; // namespace a4sh

#endif // PIPELINEDESC_HPP

