#include "CuiPromptReplxx.hpp"

namespace CuiPrompt {

// グローバル状態管理
CuiPromptReplxx *g_CuiPromptReplxx = nullptr;


// 文字列から replxx の Color 列挙型に変換する関数
int string_to_color(const std::string& str) {
    if (str == "BLACK") return (int)replxx::Replxx::Color::BLACK;
    if (str == "RED") return (int)replxx::Replxx::Color::RED;
    if (str == "GREEN") return (int)replxx::Replxx::Color::GREEN;
    if (str == "BROWN") return (int)replxx::Replxx::Color::BROWN;
    if (str == "BLUE") return (int)replxx::Replxx::Color::BLUE;
    if (str == "MAGENTA") return (int)replxx::Replxx::Color::MAGENTA;
    if (str == "CYAN") return (int)replxx::Replxx::Color::CYAN;
    if (str == "LIGHTGRAY") return (int)replxx::Replxx::Color::LIGHTGRAY;
    if (str == "GRAY") return (int)replxx::Replxx::Color::GRAY;
    if (str == "BRIGHTRED") return (int)replxx::Replxx::Color::BRIGHTRED;
    if (str == "BRIGHTGREEN") return (int)replxx::Replxx::Color::BRIGHTGREEN;
    if (str == "YELLOW") return (int)replxx::Replxx::Color::YELLOW;
    if (str == "BRIGHTBLUE") return (int)replxx::Replxx::Color::BRIGHTBLUE;
    if (str == "BRIGHTMAGENTA") return (int)replxx::Replxx::Color::BRIGHTMAGENTA;
    if (str == "BRIGHTCYAN") return (int)replxx::Replxx::Color::BRIGHTCYAN;
    if (str == "WHITE") return (int)replxx::Replxx::Color::WHITE;
    if (str == "DEFAULT") return (int)replxx::Replxx::Color::DEFAULT;
    return (int)replxx::Replxx::Color::DEFAULT;
}
#if 0 // unused
std::string color_to_string(int color) {
    if (color == (int)replxx::Replxx::Color::BLACK) return "BLACK";
    if (color == (int)replxx::Replxx::Color::RED) return "RED";
    if (color == (int)replxx::Replxx::Color::GREEN) return "GREEN";
    if (color == (int)replxx::Replxx::Color::BROWN) return "BROWN";
    if (color == (int)replxx::Replxx::Color::BLUE) return "BLUE";
    if (color == (int)replxx::Replxx::Color::MAGENTA) return "MAGENTA";
    if (color == (int)replxx::Replxx::Color::CYAN) return "CYAN";
    if (color == (int)replxx::Replxx::Color::LIGHTGRAY) return "LIGHTGRAY";
    if (color == (int)replxx::Replxx::Color::GRAY) return "GRAY";
    if (color == (int)replxx::Replxx::Color::BRIGHTRED) return "BRIGHTRED";
    if (color == (int)replxx::Replxx::Color::BRIGHTGREEN) return "BRIGHTGREEN";
    if (color == (int)replxx::Replxx::Color::YELLOW) return "YELLOW";
    if (color == (int)replxx::Replxx::Color::BRIGHTBLUE) return "BRIGHTBLUE";
    if (color == (int)replxx::Replxx::Color::BRIGHTMAGENTA) return "BRIGHTMAGENTA";
    if (color == (int)replxx::Replxx::Color::BRIGHTCYAN) return "BRIGHTCYAN";
    if (color == (int)replxx::Replxx::Color::WHITE) return "WHITE";
    if (color == (int)replxx::Replxx::Color::DEFAULT) return "DEFAULT";
    return "DEFAULT";
}
#endif

// completionCallback
static replxx::Replxx::completions_t completionCallback(std::string const& line, int& contextLen) {
    replxx::Replxx::completions_t completions;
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
    CuiPrompt::Dictionary &command_dictionary = g_CuiPromptReplxx->command_dictionary;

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
            completions.emplace_back(f);
            completed = true;
        }
        if (completed) {
            // contextLen を更新する
            // scan_directory_files() が
            //      追加分を返す場合: file_part.length()
            //      "dir/file1.txt" のようにフルパスで返す場合: prefix.length()
            contextLen = static_cast<int>(prefix.length());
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
                completions.push_back(cmd.name);
                completed = true;
            }
        }
        if (completed) contextLen = static_cast<int>(prefix.length());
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
                            completions.push_back(f);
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
                            completions.push_back(sub);
                            completed = true;
                        }
                    }
                } else if (pinfo->type == CuiPrompt::CompleteInfo::Type::FindCmd) {
                    std::vector<std::string> files = scan_path_commands(prefix);
                    if (files.size() > 0) {
                        for (auto f : files) {
                            completions.push_back(f);
                            completed = true;
                        }
                    }
                }
            }
        }
        if (completed) contextLen = static_cast<int>(prefix.length());
    }
    if (!completed) { // パス名補完する
        std::vector<std::string> files = scan_directory_files(prefix);
        if (files.size() > 0) {
            for (auto f : files) {
                completions.push_back(f);
                completed = true;
            }
        }
        if (completed) contextLen = static_cast<int>(prefix.length());
    }
    return completions;
}
static replxx::Replxx::hints_t hintCallback(std::string const& line, int& contextLen, replxx::Replxx::Color& color) {
    std::vector<std::string> words = CuiPrompt::split(line, ' ');
    replxx::Replxx::hints_t hints;
    CuiPrompt::Dictionary &command_dictionary = g_CuiPromptReplxx->command_dictionary;

    if (words.size() > 0) {
        auto it = std::find_if(
                command_dictionary.dict.begin(), command_dictionary.dict.end()
                , [&](const CuiPrompt::Command& c){ return c.name == words[0]; }
                );
        if (it != command_dictionary.dict.end()) {
            struct CuiPrompt::CompleteInfo *pinfo = it->get_pinfo(line);
            if (pinfo && !pinfo->hint.empty()) {
                hints.push_back(line + pinfo->hint);
                contextLen = line.length();
                color = replxx::Replxx::Color::GRAY;
            }
        }
    }
    return hints;
}
static void highlighter_callback(std::string const& line, replxx::Replxx::colors_t& colors) {
    size_t last_space_pos = line.find_last_of(" \t");
    CuiPrompt::Dictionary &command_dictionary = g_CuiPromptReplxx->command_dictionary;

    std::string first_word = (last_space_pos == std::string::npos) ? line : line.substr(0, last_space_pos);
    auto it = std::find_if(
            command_dictionary.dict.begin(), command_dictionary.dict.end()
            , [&](const CuiPrompt::Command& c){ return c.name == first_word; }
            );
    if (it != command_dictionary.dict.end()) {
        std::fill_n(colors.begin(), first_word.length()
                , (replxx::Replxx::Color)string_to_color(it->attr.color_name)
                );
    }
}

CuiPromptReplxx::CuiPromptReplxx() : CuiPrompt::CuiPromptInterface() {
    g_CuiPromptReplxx = this;
    this->lib_name = "replxx";

    // --- キーバインドの設定 ---

    // Ctrl+C が押された時の挙動
    this->rx.bind_key(replxx::Replxx::KEY::control('C'), [&](char32_t code) {
            (void)code;
            exitReason = ExitReason::CTRL_C;
            return replxx::Replxx::ACTION_RESULT::BAIL; 
            // BAIL を返すと、rx.input() は即座に nullptr を返して終了します
            });

    // Ctrl+D が押された時の挙動
    this->rx.bind_key(replxx::Replxx::KEY::control('D'), [&](char32_t code) {
            (void)code;
            exitReason = ExitReason::CTRL_D;
            return replxx::Replxx::ACTION_RESULT::BAIL;
            });
}
int CuiPromptReplxx::init(const char *dict_file, const char *hist_file) {
    CuiPromptInterface::init(dict_file, hist_file);

    // 履歴ファイルの読み込み
    this->rx.history_load(this->history_file);

    // --- 【1. 複数ワード補完（チルダ展開対応版）】 ---
    this->rx.set_completion_callback(completionCallback);

    // --- 【2. ヒント機能 / 3. 構文強調】 ---
    this->rx.set_hint_callback(hintCallback);
    this->rx.set_highlighter_callback(highlighter_callback);
    return 0;
}
int CuiPromptReplxx::end(void) {
    return 0;
}
int CuiPromptReplxx::get_line(std::string &s) {
    this->exitReason = ExitReason::NONE;
    char const* line = this->rx.input(this->PSx.c_str());

    if (line == nullptr) {
        // nullptr の時、設定したフラグをチェックして理由を判別
        if (exitReason == ExitReason::CTRL_D) { // Ctrl-D (EOF), stream closed
            std::cout << std::endl << "[Ctrl+D (EOF)]" << std::endl;
            return -1;
        } else if (exitReason == ExitReason::CTRL_C) {
            std::cout << std::endl << "[Ctrl+C (interrupted)]" << std::endl;
            // 必要に応じて continue して入力を継続させることも可能
            return -2;
        } else {
            // その他の理由（シグナルや別スレッドからの操作など）
            std::cout << std::endl << "[signaled]" << std::endl;
            return -3;
        }
    }

    std::string input(line);
    // `line` NOT need free nor delete

    s = input;
    return 0;
}
int CuiPromptReplxx::history_add(const std::string &input) {
    this->rx.history_add(input);
    return 0;
}
// 履歴ファイルの保存
int CuiPromptReplxx::history_save(void) {
#if 0
    /* Save REPL's history into given file.
     *
     * Saving means loading existing history from given file,
     * merging it with current history sorted by timestamps,
     * saving merged version to given file,
     * keeping original (NOT merged) version as current REPL's history.
     */
    this->rx.history_save(this->history_file);
#else
    /* Synchronize REPL's history with given file.
     *
     * Synchronizing means loading existing history from given file,
     * merging it with current history sorted by timestamps,
     * saving merged version to given file,
     * keeping merged version as current REPL's history.
     *
     * This call is an equivalent of calling:
     * history_save( "some-file" );
     * history_load( "some-file" );
     */
    this->rx.history_sync(this->history_file);
#endif
    return 0;
}
int CuiPromptReplxx::usage(bool detail_hist, bool detail_dict) {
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

