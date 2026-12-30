#pragma once
#ifndef REDIRECTDESC_HPP
#define REDIRECTDESC_HPP

#include <stdint.h>
#include <cctype>
#include <cstdio>
#include <string>
#include <string_view>

#include <fcntl.h>
#include <unistd.h>

#include "Util.hpp"

namespace a4sh {

    struct RedirectDesc {
        std::string ioNumber;   // [0-2] | '&'
        std::string opRedirect; // '>' | '>>' | '<' | '>&' [0-2] | '<&' [0-2]
        std::string argument;   // [0-2] | FILE

        // 子プロセス内でリダイレクトを1つずつ適用する補助関数
        bool apply_single_redirect() const {
            // 1. 対象となる元のFD (target_fd) を決定
            int target_fd = -1;
            bool is_both = (this->ioNumber == "&");

            if (!is_both && !this->ioNumber.empty()) {
                // std::stoi の代わりに安全な関数を使用
                if (!util::parse_fd(this->ioNumber, target_fd)) {
                    std::cerr << "Pipeline Error: Invalid ioNumber \"" << this->ioNumber << "\"\n";
                    return false;
                }
            } else {
                // ioNumber が空の場合、演算子からデフォルトを決定
                if (this->opRedirect == "<" || this->opRedirect == "<&") {
                    target_fd = STDIN_FILENO;
                } else {
                    target_fd = STDOUT_FILENO; // ">", ">>", ">&" のデフォルト
                }
            }

            // 2. 演算子に応じた処理
            if (this->opRedirect == ">" || this->opRedirect == ">>") {
                // --- ファイルへのリダイレクト（書き込み） ---
                int flags = O_WRONLY | O_CREAT;
                if (this->opRedirect == ">>") {
                    flags |= O_APPEND;
                } else {
                    flags |= O_TRUNC;
                }

                // ユーザーが書き込み可能な権限 (0644) でオープン
                int file_fd = open(this->argument.c_str(), flags, 0644);
                if (file_fd < 0) {
                    perror(("open failed for " + this->argument).c_str());
                    return false;
                }

                if (is_both) {
                    // &> file のパターン (標準出力と標準エラーの両方を向ける)
                    dup2(file_fd, STDOUT_FILENO);
                    dup2(file_fd, STDERR_FILENO);
                } else {
                    dup2(file_fd, target_fd);
                }
                close(file_fd); // dup2した後は元のファイルFDは閉じてよい

            } else if (this->opRedirect == "<") {
                // --- ファイルからのリダイレクト（読み込み） ---
                int file_fd = open(this->argument.c_str(), O_RDONLY);
                if (file_fd < 0) {
                    perror(("open failed for " + this->argument).c_str());
                    return false;
                }
                dup2(file_fd, target_fd);
                close(file_fd);

            } else if (this->opRedirect == ">&" || this->opRedirect == "<&") {
                // --- FDの複製・統合 (例: 1>&2 や <&0) ---
                // argument が数値（FD）であることを想定
                int src_fd = -1;
                // std::stoi の代わりに安全な関数を使用
                if (!util::parse_fd(this->argument, src_fd)) {
                    std::cerr << "Pipeline Error: Invalid FD argument \"" << this->argument << "\"\n";
                    return false;
                }
                if (is_both) {
                    // 通常あまり無いが、文法上存在する場合のセーフティ
                    dup2(src_fd, STDOUT_FILENO);
                    dup2(src_fd, STDERR_FILENO);
                } else {
                    // target_fd 側を src_fd と同じにする
                    // 例: ioNumber="1", op=">&", arg="2" -> dup2(2, 1)
                    dup2(src_fd, target_fd);
                }
            }
            return true;
        }
    };

    // リダイレクト1つを「親プロセス側で」事前に処理する補助関数
    // 成功したら、適用すべきターゲットFD(0,1,2など)と、オープンしたファイルFDのペアを返す
    // 複製(>&)の場合は、ファイルFDの代わりにターゲットにする側のFDをそのまま入れる
    struct PreparedRedirect {
        int target_fd; // 最終的に上書きしたいFD (例: STDOUT_FILENO)
        int opened_fd; // 親がopenしたFD。FD複製の時は、複製元のFD番号が入る
        bool is_both;  // &> のフラグ
        bool is_fd_copy; // >& や <& のフラグ
    };

}; // namespace a4sh

#endif // REDIRECTDESC_HPP
