#include "CuiPromptLinenoise.hpp"
#include <errno.h>

namespace CuiPrompt {

// グローバル状態管理
CuiPromptLinenoise *g_CuiPromptLinenoise = nullptr;

// completionCallback
static void completionCallback(const char *buf, linenoiseCompletions *lc) {
    const std::string line(buf);
    bool completed = false;

    // 最後のスペースを探して、補完対象の単語（プレフィックス）を切り出す
    size_t first_space_pos = line.find_first_of(" \t");
    size_t last_space_pos = line.find_last_of(" \t");
    std::string prefix = (last_space_pos == std::string::npos) 
                         ? line 
                         : line.substr(last_space_pos + 1);
    std::string header = (last_space_pos == std::string::npos) 
                         ? std::string("")
                         : line.substr(0, last_space_pos);
    std::string first_word = (first_space_pos == std::string::npos) 
                         ? line
                         : line.substr(0, first_space_pos);
    CuiPrompt::trim(first_word);
    std::vector<std::string> words = CuiPrompt::split(line, ' ');
    CuiPrompt::Dictionary &command_dictionary = g_CuiPromptLinenoise->command_dictionary;

    if (is_path_like(prefix)) {
        // 辞書検索よりもパス補完を優先する

        // 最後のスラッシュ以降（ファイル名部分）の長さを contextLen にする
        size_t last_slash = prefix.find_last_of("/\\");
        std::string file_part = (last_slash == std::string::npos)
            ? prefix
            : prefix.substr(last_slash + 1);

        // ディレクトリ検索を実行して候補に追加
        std::vector<std::string> files = scan_directory_files(prefix);
        for (const auto& f : files) {
            // linenoise仕様：前方の単語ととスペースを先頭に結合したフルパスを登録する
            std::string full_completion = line.substr(0, last_space_pos)  + " " + f;
            linenoiseAddCompletion(lc, full_completion.c_str());
            completed = true;
        }
    } else if (last_space_pos == std::string::npos) {
        // --- 1ワード目：コマンド名補完 ---
        std::vector<CuiPrompt::Command> sorted_cmds = command_dictionary.dict;
        std::sort(sorted_cmds.begin(), sorted_cmds.end()
                , [](const CuiPrompt::Command& a, const CuiPrompt::Command& b) {
                    return a.attr.execute_count > b.attr.execute_count;
                });
        for (const auto& cmd : sorted_cmds) {
            if (cmd.name.rfind(line, 0) == 0) {
                linenoiseAddCompletion(lc, cmd.name.c_str());
                completed = true;
            }
        }
    } else {
        // --- 2ワード目以降の補完 ---
        auto it = std::find_if(
                command_dictionary.dict.begin(), command_dictionary.dict.end()
                , [&](const CuiPrompt::Command& c){ return c.name == first_word; }
                );

        if (it != command_dictionary.dict.end()) {
            struct CuiPrompt::CompleteInfo *pinfo = it->get_pinfo(line);
            if (pinfo) {
                if (pinfo->type == CuiPrompt::CompleteInfo::Type::ScanDir) {
                    std::vector<std::string> files = scan_directory_files(prefix);
                    if (files.size() > 0) {
                        for (auto f : files) {
                            // linenoise仕様：1単語目とスペースを先頭に結合したフルパスを登録する
                            std::string full_completion = first_word + " " + f;
                            linenoiseAddCompletion(lc, full_completion.c_str());
                            completed = true;
                        }
                    }
                } else if (false
                        | (pinfo->type == CuiPrompt::CompleteInfo::Type::ParamList)
                        | (pinfo->type == CuiPrompt::CompleteInfo::Type::OptShort)
                        | (pinfo->type == CuiPrompt::CompleteInfo::Type::OptLong)
                        ) {
                    // 通常のサブコマンド補完
                    for (const auto& sub : pinfo->list) {
                        if (sub.rfind(prefix, 0) == 0) {
                            std::string full_completion = first_word + " " + sub;
                            linenoiseAddCompletion(lc, full_completion.c_str());
                            completed = true;
                        }
                    }
                } else if (pinfo->type == CuiPrompt::CompleteInfo::Type::FindCmd) {
                    std::vector<std::string> files = scan_path_commands(prefix);
                    if (files.size() > 0) {
                        for (auto f : files) {
                            // linenoise仕様：1単語目とスペースを先頭に結合したフルパスを登録する
                            std::string full_completion = first_word + " " + f;
                            linenoiseAddCompletion(lc, full_completion.c_str());
                            completed = true;
                        }
                    }
                }
            }
        }
    }
    if (!completed) { // パス名補完する
        std::vector<std::string> files = scan_directory_files(prefix);
        for (const auto& f : files) {
            // linenoise仕様：前方の単語ととスペースを先頭に結合したフルパスを登録する
            std::string full_completion = line.substr(0, last_space_pos)  + " " + f;
            linenoiseAddCompletion(lc, full_completion.c_str());
            completed = true;
        }
    }
}

CuiPromptLinenoise::CuiPromptLinenoise() : CuiPrompt::CuiPromptInterface() {
    g_CuiPromptLinenoise = this;
    this->lib_name = "linenoise";
}
int CuiPromptLinenoise::init(const char *dict_file, const char *hist_file) {
    CuiPromptInterface::init(dict_file, hist_file);

    // 履歴ファイルの読み込み
    linenoiseHistoryLoad(hist_file);
    linenoiseSetCompletionCallback(completionCallback);

    return 0;
}
int CuiPromptLinenoise::end(void) {
    return 0;
}
int CuiPromptLinenoise::get_line(std::string &s) {
    errno = 0;
    char *line = linenoise(g_CuiPromptLinenoise->PSx.c_str());

    if (line == nullptr) {
        if (errno == ENOENT) { // Ctrl-D (EOF), stream closed
            // Ctrl+D の時は 2 (ENOENT) がセットされて戻ってきます
            std::cout << std::endl << "[Ctrl+D (EOF)]" << std::endl;
            return -1;
        } else if (errno == EAGAIN) {
            // linenoise の内部で Ctrl+C が押されると errno に EAGAIN がセットされます
            std::cout << std::endl << "[Ctrl+C (interrupted)]" << std::endl;
            return -2;
        } else {
            // その他のシステムエラー
            std::cout << std::endl << "[linenoise system error:" << errno << "]" << std::endl;
            return -3;
        }
    }

    std::string input(line);
    std::free(line); // メモリの即時解放

    s = input;
    return 0;
}
int CuiPromptLinenoise::history_add(const std::string &input) {
    linenoiseHistoryAdd(input.c_str());
    return 0;
}
// 履歴ファイルの保存
int CuiPromptLinenoise::history_save(void) {
    linenoiseHistorySave(this->history_file.c_str());
    return 0;
}
int CuiPromptLinenoise::usage(bool detail_hist, bool detail_dict) {
    std::cout << this->lib_name << ": REPL with completion, self-learning dictionary, and history" << std::endl;
    std::cout << std::endl;
    if (detail_hist) {
        std::cout << "[History Navigation]" << std::endl;
        std::cout << "Use the up and down arrow keys to cycle through command history" << std::endl;
        std::cout << std::endl;
    }
    if (detail_dict) {
        std::cout << "[Dictionary Management Commands]" << std::endl;
        std::cout << "- List registered entries" << std::endl;
        std::cout << "    :list" << std::endl;
        std::cout << "- Manual registration" << std::endl;
        std::cout << "    :set [cmd] [is_file(0 or 1)] [Hint] [sub1] [sub2]..." << std::endl;
        std::cout << "- Delete" << std::endl;
        std::cout << "    :del [cmd]" << std::endl;
        std::cout << std::endl;
    }
    return 0;
}

}; // namespace CuiPrompt

