#pragma once
#ifndef COMMANDDESC_HPP
#define COMMANDDESC_HPP

#include <stdint.h>
#include <string>
#include <string_view>
#include <vector>

#include <fcntl.h>
#include <unistd.h>

#include "CommandType.hpp"
#include "RedirectDesc.hpp"

namespace a4sh {
    class ShellContext;
    using func_ptr_t = int (ShellContext::*)(const std::vector<std::string>&);

    // ベースクラス
    struct CommandBase {
        virtual ~CommandBase() = default;
    };

    // 単一のコマンドを表すノード (例: ls, grep abc)
    struct CommandDesc : public CommandBase {
        CommandType command_type;
        std::string command_name;
        std::string command_path;
        ShellContext &shctx;
        std::vector<std::string> argv;
        std::vector<RedirectDesc> redirects;
        std::vector<std::string> arguments;
        bool builtin_command = false;
        func_ptr_t builtin_func_ptr = nullptr;

        CommandDesc(ShellContext &parent) : shctx(parent) {}
        CommandDesc(ShellContext &parent
                , std::vector<std::string> args
                , std::vector<RedirectDesc> rds)
            : shctx(parent), argv(std::move(args)), redirects(std::move(rds)) {}

        int setName(const std::string &name);
        int setArgs(const std::vector<std::string> &args) {
            this->arguments = args;
            this->argv.insert(this->argv.end(), this->arguments.begin(), this->arguments.end());

            for (size_t i=0; i<this->argv.size(); i++) {
                XOUT(xout_debug) << "args[" << i << "]=" << this->argv[i] << std::endl;
            }

            return 0;
        }

        int execute(bool bg);

        bool prepare_redirects_in_parent(std::vector<PreparedRedirect>& prepared_list) {
            for (const auto& redir : this->redirects) {
                PreparedRedirect prep;
                prep.is_both = (redir.ioNumber == "&");
                prep.is_fd_copy = (redir.opRedirect == ">&" || redir.opRedirect == "<&");

                // 1. 対象となるターゲットFDを決定
                if (!prep.is_both && !redir.ioNumber.empty()) {
                    // std::stoi の代わりに安全な関数を使用
                    if (!util::parse_fd(redir.ioNumber, prep.target_fd)) {
                        std::cerr << "Pipeline Error: Invalid ioNumber \"" << redir.ioNumber << "\"\n";
                        return false;
                    }
                } else {
                    if (redir.opRedirect == "<" || redir.opRedirect == "<&") {
                        prep.target_fd = STDIN_FILENO;
                    } else {
                        prep.target_fd = STDOUT_FILENO;
                    }
                }

                // 2. 演算子に応じたオープン処理 (親プロセスで実行)
                if (prep.is_fd_copy) {
                    // FDの複製・統合（1>&2 など）はファイルを開かないので、番号を控えるだけ
                    // argument (複製元のFD) も同様に安全にパース
                    if (!util::parse_fd(redir.argument, prep.opened_fd)) {
                        std::cerr << "Pipeline Error: Invalid FD argument \"" << redir.argument << "\"\n";
                        return false;
                    }
                } else {
                    // ファイルのオープン
                    int flags = 0;
                    if (redir.opRedirect == ">")       flags = O_WRONLY | O_CREAT | O_TRUNC;
                    else if (redir.opRedirect == ">>") flags = O_WRONLY | O_CREAT | O_APPEND;
                    else if (redir.opRedirect == "<")  flags = O_RDONLY;

                    // マルチスレッド安全のため、ここでも O_CLOEXEC を付与
                    flags |= O_CLOEXEC;

                    int fd = open(redir.argument.c_str(), flags, 0644);
                    if (fd < 0) {
                        // ここでエラーを検知. 親プロセスなので、即座に中断の判断ができる
                        std::cerr << "Pipeline Error: Failed to open file \"" << redir.argument 
                            << "\" (" << strerror(errno) << ")" << std::endl;
                        return false;
                    }
                    prep.opened_fd = fd;
                }
                prepared_list.push_back(prep);
            }
            return true;
        }
    };

}; // namespace a4sh

#endif // COMMANDDESC_HPP
