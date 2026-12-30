#include "CuiPromptLibedit.hpp"

namespace CuiPrompt {

// グローバル状態管理
CuiPromptLibedit *g_CuiPromptLibedit = nullptr;

// Ctrl+C が押されたときに呼び出される libedit 専用のカスタム関数
static unsigned char on_ctrl_c_pressed_status = 0;
static unsigned char on_ctrl_c_pressed(EditLine *el, int ch) {
    (void)el;
    (void)ch;
    // CC_EOF を返すと、el_gets() は入力を終了し、即座に NULL を返します。
    // (内部の文字カウント count には 0 が入るか、あるいは環境により -1 になります)
    on_ctrl_c_pressed_status = CC_EOF;
    return CC_EOF; 
}

static char* prompt_callback([[maybe_unused]] EditLine* el) {
    return const_cast<char*>(g_CuiPromptLibedit->PSx.c_str());
}

// completionCallback
static unsigned char completionCallback(EditLine* el, [[maybe_unused]] int ch) {
    const LineInfo* li = el_line(el);
    if (li == nullptr) return CC_ERROR;

    const std::string line(li->buffer, li->cursor - li->buffer);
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
    CuiPrompt::Dictionary &command_dictionary = g_CuiPromptLibedit->command_dictionary;
    std::vector<std::string> matches;
    std::string current_input_token;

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
            matches.push_back(f);
            completed = true;
        }
    } else if (last_space_pos == std::string::npos) {
        // --- 1ワード目：コマンド名補完 ---
        current_input_token = line;
        std::vector<CuiPrompt::Command> sorted_cmds = command_dictionary.dict;
        std::sort(sorted_cmds.begin(), sorted_cmds.end()
                , [](const CuiPrompt::Command& a, const CuiPrompt::Command& b) {
                    return a.attr.execute_count > b.attr.execute_count;
                });
        for (const auto& cmd : sorted_cmds) {
            if (cmd.name.rfind(line, 0) == 0) {
                matches.push_back(cmd.name);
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
                            matches.push_back(f);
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
                            matches.push_back(sub);
                            completed = true;
                        }
                    }
                } else if (pinfo->type == CuiPrompt::CompleteInfo::Type::FindCmd) {
                    std::vector<std::string> files = scan_path_commands(prefix);
                    if (files.size() > 0) {
                        for (auto f : files) {
                            matches.push_back(f);
                            completed = true;
                        }
                    }
                }
            }
        }
        current_input_token = prefix;
    }
    if (!completed) { // パス名補完する
        std::vector<std::string> files = scan_directory_files(prefix);
        if (files.size() > 0) {
            for (auto f : files) {
                matches.push_back(f);
                completed = true;
            }
        }
        current_input_token = prefix;
    }

    if (!matches.empty()) {
        std::string common_prefix = CuiPrompt::find_longest_common_prefix(matches);
        if (common_prefix.length() > current_input_token.length()) {
            std::string diff = common_prefix.substr(current_input_token.length());
            el_insertstr(el, diff.c_str());
            return CC_REFRESH;
        }
        if (matches.size() > 1) {
            std::cout << "\n";
            std::vector<std::string> sorted_matches = matches;
            std::sort(sorted_matches.begin(), sorted_matches.end());
            for (const auto& match : sorted_matches) {
                std::cout << match << "  ";
            }
            std::cout << "\n";
            return CC_REDISPLAY;
        }
    }

    return CC_NORM;
}

CuiPromptLibedit::CuiPromptLibedit() : CuiPrompt::CuiPromptInterface() {
    g_CuiPromptLibedit = this;
    this->lib_name = "libedit";
}
int CuiPromptLibedit::init(const char *dict_file, const char *hist_file) {
    CuiPromptInterface::init(dict_file, hist_file);
    this->el = el_init(this->PSx.c_str(), stdin, stdout, stderr);
    el_set(this->el, EL_PROMPT, prompt_callback);
    el_set(this->el, EL_EDITOR, "emacs");

    // 1. Ctrl+C によるシグナル発火を止めて libedit 内に文字として通す
    el_set(this->el, EL_SETTY, "-d", "-isig", NULL); // for ignore Ctrl+C (don't generate SIGINT)
    // 2. Ctrl+C (^C) が押されたら「ED_COMMAND（コマンドモードへの移行、または中断）」や 
    //    libedit固有の終了アクション（ed-command または好きな関数）をバインドする。
    //    最も簡単なのは、ed-command にマップし、自作のカスタム関数で CC_EOF を返す方法です。
    //    自作の関数を "custom-ctrl-c" という名前で libedit に登録
    el_set(this->el, EL_ADDFN, "custom-ctrl-c", "Handles Ctrl+C key", on_ctrl_c_pressed);
    // 3. Ctrl+C キー（文字コード \x03 = ^C）に、登録した関数をバインドする
    //    第2引数は "bind [キー] [登録した関数名]" という形式の文字列を渡します
#if 0 // C-only (compile error occurs on C++)
    el_parse(el, 3, (const char*[]){"bind", "^C", "custom-ctrl-c"});
#else
    const char* argv[] = {"bind", "^C", "custom-ctrl-c"};
    el_parse(this->el, 3, argv);
#endif


    // 履歴管理オブジェクトの初期化とロード設定
    this->hist = history_init();
    history(this->hist, &this->ev, H_SETSIZE, 100); // 履歴保持数を100件に指定

    // 履歴ファイルの読み込み
    history(this->hist, &this->ev, H_LOAD, hist_file);
    // エディタオブジェクトに自作の履歴ポインタをアソシエーション
    el_set(this->el, EL_HIST, history, this->hist);

    // 補完のバインド
    el_set(this->el, EL_ADDFN, "custom-complete", "Custom completion", completionCallback);
    el_set(this->el, EL_BIND, "^I", "custom-complete", NULL);

    return 0;
}
int CuiPromptLibedit::end(void) {
    el_end(this->el);
    return 0;
}
int CuiPromptLibedit::get_line(std::string &s) {
    int count;
    errno = 0;
    on_ctrl_c_pressed_status = 0;
    const char* line = el_gets(this->el, &count);

    if (line == nullptr) {
        // NULL が返ってきた原因を判定
        if (on_ctrl_c_pressed_status == CC_EOF) {
            std::cout << std::endl << "[Ctrl+C (interrupted)]" << std::endl;
            on_ctrl_c_pressed_status = 0;
            return -2;
        } else if (count == 0) { // Ctrl-D (EOF), stream closed
            // countが 0 の場合は、入力文字数ゼロでの終了、つまり Ctrl+D (EOF)
            std::cout << std::endl << "[Ctrl+D (EOF)]" << std::endl;
            return -1;
        } else if ((count == -1 && errno == EINTR) || (count == -1 && errno == EAGAIN)) {
            // countが -1 で errno が EINTR の場合は、シグナル（Ctrl+C）による中断
            std::cout << std::endl << "[Ctrl+C (interrupted)]" << std::endl;
            return -2;
        } else {
            // その他の重大なI/Oエラーなど
            std::cout << std::endl << "[libedit error:" << errno << "]" << std::endl;
            return -3;
        }
    }
    // std::cout << std::endl << "[libedit input:" << line << "]" << std::endl;

    std::string input(line);
    if (!input.empty() && input.back() == '\n') input.pop_back();

    s = input;
    return 0;
}
int CuiPromptLibedit::history_add(const std::string &input) {
    history(this->hist, &this->ev, H_ENTER, input.c_str());
    return 0;
}
// 履歴ファイルの保存
int CuiPromptLibedit::history_save(void) {
    history(this->hist, &this->ev, H_SAVE, this->history_file.c_str());
    history_end(this->hist); // 履歴オブジェクトのメモリ解放
    return 0;
}
int CuiPromptLibedit::usage(bool detail_hist, bool detail_dict) {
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

