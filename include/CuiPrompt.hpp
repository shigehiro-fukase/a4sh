#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <map>
#include <set>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <functional>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <unordered_set>
#include <vector>
#include <unistd.h> // access(), X_OK 用
#include <pwd.h>    // getpwuid() 用

namespace CuiPrompt {
    // シグナルチェック用関数の型を定義
    using SignalCheckCallback = std::function<bool()>;

    // コールバックを登録する関数
    void set_signal_check_callback(SignalCheckCallback cb);

    int wait_for_input(void);

    static inline long long get_current_timestamp() {
        auto now = std::chrono::system_clock::now();
        return std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    }

    static inline bool is_path_like(const std::string& prefix) {
        if (prefix.empty()) {
            return false;
        }
        // 1. Contains a forward slash or a backslash
        if (prefix.find_first_of("/\\") != std::string::npos) {
            return true;
        }
        // 2. Starts with ".", "..", or "~"
        if (prefix == "." || prefix == ".." || prefix == "~") {
            return true;
        }
        if (prefix.rfind("./", 0) == 0 || prefix.rfind("../", 0) == 0 || prefix.rfind("~/", 0) == 0) {
            return true;
        }
        return false;
    }

    // チルダ「~」を環境変数 HOME の値に動的置換する
    static inline std::string expand_tilde(const std::string& path) {
        if (path.empty()) return path;

        // 先頭の1文字が '~' であるかを厳密にチェック
        if (path[0] == '~') {
            const char* home = std::getenv("HOME");
            if (home == nullptr) return path;
            std::string home_str(home);

            if (path.length() == 1) return home_str;
            if (path[1] == '/') {
                std::string expanded = path;
                expanded.replace(0, 1, home_str);
                return expanded;
            }
        }
        return path;
    }

    // UNIXシェルの直感に合わせた「検索ディレクトリ」と「接頭辞」の厳密な切り出し
    // 引数: input_path = ユーザーが入力した2単語目のパス全体 (例: "../.git")
    // 戻り値: pairのファースト = 探索先ディレクトリ (例: ".."), セカンド = 絞り込み用の接頭辞 (例: ".git")
    static inline std::pair<std::string, std::string> split_path_and_prefix(const std::string& input_path) {

        // C++17規格の親パス・隠しファイル厳密切り出し
        std::string expanded = expand_tilde(input_path);

        // 単体が ".." の場合は「ディレクトリ」として扱う
        if (expanded == "..") {
            return {"..", ""};
        }
        // 末尾がスラッシュの場合は「ディレクトリ」として扱う
        if (!expanded.empty() && expanded.back() == '/') {
            return {expanded, ""};
        }

        size_t last_slash = expanded.find_last_of('/');
        if (last_slash != std::string::npos) {
            return {expanded.substr(0, last_slash + 1), expanded.substr(last_slash + 1)};
        }

        // スラッシュがなく、".." でもなければ、カレント内の接頭辞
        // (例: ".", ".git", "src")
        return {".", expanded};
    }

    // ディレクトリ内のファイル・フォルダのインテリジェントスキャン
    // 引数: original_input = ユーザーの生の入力文字列 (画面表記を崩さず復元するために使用)
    // 戻り値: 条件に合致する、画面に返すべき補完候補の文字列ベクター
    static inline std::vector<std::string> scan_directory_files(const std::string& original_input) {
        std::vector<std::string> matches;
        auto [search_dir, prefix] = split_path_and_prefix(original_input);

        try {
            namespace fs = std::filesystem;

            if (fs::exists(search_dir) && fs::is_directory(search_dir)) {
                for (const auto& entry : fs::directory_iterator(search_dir)) {
                    std::string name = entry.path().filename().string();

                    // 物理的なドット自身は除外
                    if (name == "." || name == "..") continue;

                    // 隠しファイルのインテリジェントフィルタリング
                    if (name.rfind(".", 0) == 0) {
                        if (prefix.empty() || prefix.rfind(".", 0) != 0) continue;
                    }
                    // 接頭辞（prefix）との前方一致チェック
                    if (name.rfind(prefix, 0) != 0) continue;

                    // ユーザーの入力スタイル（~ や相対パスの構造）に合わせて候補文字列を復元
                    std::string candidate_path;
                    if (original_input == "..") {
                        candidate_path = "../" + name;
                    } else if (!original_input.empty() && original_input.back() == '/') {
                        candidate_path = original_input + name;
                    } else {
                        size_t last_slash = original_input.find_last_of('/');
                        if (last_slash != std::string::npos) {
                            candidate_path = original_input.substr(0, last_slash + 1) + name;
                        } else {
                            candidate_path = name;
                        }
                    }

                    if (entry.is_directory()) candidate_path += "/";
                    matches.push_back(candidate_path);
                }
            }
        } catch (...) {}
        return matches;
    }
    // 環境変数 PATH 内の実行可能コマンドのインテリジェントスキャン
    // 引数:
    //   original_input = ユーザーの生の入力文字列 (コマンド名、フルパス、~/... 表記に対応)
    //   sort_matches   = true の場合、補完候補をアルファベット順にソートする (デフォルト: false)
    // 戻り値: 条件に合致する、画面に返すべき補完候補の文字列ベクター (実行可能ファイルのみ)
    static inline std::vector<std::string> scan_path_commands(
            const std::string& original_input,
            bool sort_matches = false
            ) {
        std::vector<std::string> matches;

        const char* path_env = std::getenv("PATH");
        if (!path_env || *path_env == '\0') {
            return matches;
        }

        // ホームディレクトリの取得（環境変数 HOME を優先し、無ければ passwd から取得）
        std::string home_dir;
        const char* home_env = std::getenv("HOME");
        if (home_env && *home_env != '\0') {
            home_dir = home_env;
        } else if (struct passwd* pw = getpwuid(getuid())) {
            if (pw->pw_dir) home_dir = pw->pw_dir;
        }
        while (home_dir.size() > 1 && home_dir.back() == '/') {
            home_dir.pop_back();
        }

        // チルダ展開用のローカルラムダ ("~" または "~/..." を home_dir に展開)
        auto expand_tilde = [&home_dir](const std::string& p) -> std::string {
            if (!home_dir.empty() && (p == "~" || p.rfind("~/", 0) == 0)) {
                return home_dir + p.substr(1);
            }
            return p;
        };

        // ユーザーが "~" 始まりで入力しているかどうかを記憶（候補文字列の表示形式を合わせるため）
        bool input_starts_with_tilde = (!home_dir.empty() && (original_input == "~" || original_input.rfind("~/", 0) == 0));

        // 比較用にチルダを展開した入力文字列を用意
        std::string expanded_input = expand_tilde(original_input);
        bool is_path_input = (expanded_input.find('/') != std::string::npos);

        std::unordered_set<std::string> seen; // 重複候補の除外用
        std::stringstream ss(path_env);
        std::string path_entry;

        namespace fs = std::filesystem;

        // PATH を ':' で分割して各ディレクトリを走査
        while (std::getline(ss, path_entry, ':')) {
            if (path_entry.empty()) {
                path_entry = ".";
            }

            // PATH 内に "~/bin" などが含まれている場合も実パスへ展開
            std::string resolved_path_entry = expand_tilde(path_entry);

            // パス文字列の末尾にある余分な '/' を正規化
            while (resolved_path_entry.size() > 1 && resolved_path_entry.back() == '/') {
                resolved_path_entry.pop_back();
            }

            try {
                fs::path search_dir(resolved_path_entry);
                if (!fs::exists(search_dir) || !fs::is_directory(search_dir)) {
                    continue;
                }

                // 入力に '/' が含まれる場合、一致する可能性のない PATH ディレクトリを事前に枝刈り
                if (is_path_input) {
                    std::string dir_prefix = (resolved_path_entry == "/") ? "/" : (resolved_path_entry + "/");
                    if (expanded_input.size() <= dir_prefix.size()) {
                        if (dir_prefix.rfind(expanded_input, 0) != 0) continue;
                    } else {
                        if (expanded_input.rfind(dir_prefix, 0) != 0) continue;
                    }
                }

                for (const auto& entry : fs::directory_iterator(search_dir, fs::directory_options::skip_permission_denied)) {
                    std::string name = entry.path().filename().string();

                    if (name == "." || name == "..") continue;

                    // 比較用の実パス文字列を構築
                    std::string full_candidate;
                    if (is_path_input) {
                        full_candidate = (resolved_path_entry == "/") ? ("/" + name) : (resolved_path_entry + "/" + name);
                    } else {
                        full_candidate = name;
                    }

                    // 展開済みの入力文字列との前方一致チェック
                    if (full_candidate.rfind(expanded_input, 0) != 0) continue;

                    // 隠しファイルのフィルタリング
                    if (name.rfind(".", 0) == 0) {
                        size_t last_slash = expanded_input.find_last_of('/');
                        std::string input_filename = (last_slash == std::string::npos)
                            ? expanded_input
                            : expanded_input.substr(last_slash + 1);
                        if (input_filename.rfind(".", 0) != 0) continue;
                    }

                    // サブディレクトリは候補から除外
                    std::error_code ec;
                    if (fs::is_directory(entry.path(), ec)) continue;

                    // 現在のユーザーに実行権限 (X_OK) があるファイルのみ対象
                    if (access(entry.path().c_str(), X_OK) != 0) continue;

                    // 画面に返す表示用文字列の構築
                    // ユーザーが "~" で入力していた場合は、先頭のホームディレクトリ部分を "~" に戻す
                    std::string display_candidate = full_candidate;
                    if (input_starts_with_tilde && display_candidate.rfind(home_dir, 0) == 0) {
                        display_candidate = "~" + display_candidate.substr(home_dir.size());
                    }

                    // 重複していなければ追加
                    if (seen.insert(display_candidate).second) {
                        matches.push_back(display_candidate);
                    }
                }
            } catch (...) {
                // 権限エラーや不正なパス要素は無視して次のディレクトリへ
            }
        }

        if (sort_matches) {
            std::sort(matches.begin(), matches.end());
        }

        return matches;
    }

    // IME候補表示や複数候補から「共通する最長一致文字列」を計算する
    // 引数: matches = 補完候補の一覧ベクター
    // 戻り値: 候補間で共通する先頭の最長文字列
    static inline std::string find_longest_common_prefix(const std::vector<std::string>& matches) {
        if (matches.empty()) return "";
        std::string prefix = matches[0];
        for (size_t i = 1; i < matches.size(); ++i) {
            while (matches[i].rfind(prefix, 0) != 0) {
                prefix = prefix.substr(0, prefix.length() - 1);
                if (prefix.empty()) return "";
            }
        }
        return prefix;
    }

    // 文字列の前方一致フィルタリング（スクリプト言語のIME風単語予測など用）
    // 引数: current_word = 入力中の単語, dictionary = 予測対象の候補プール
    static inline std::vector<std::string> filter_by_prefix(const std::string& current_word, const std::vector<std::string>& dictionary) {
        std::vector<std::string> matches;
        for (const auto& item : dictionary) {
            if (item.rfind(current_word, 0) == 0) {
                matches.push_back(item);
            }
        }
        return matches;
    }

    // std::set用（重複排除・自動ソートプール用）のオーバーロード
    static inline std::vector<std::string> filter_by_prefix(const std::string& current_word, const std::set<std::string>& dictionary) {
        std::vector<std::string> matches;
        for (const auto& item : dictionary) {
            if (item.rfind(current_word, 0) == 0) {
                matches.push_back(item);
            }
        }
        return matches;
    }

    enum class DataOrigin {
        System,
        Manual,
        Auto
    };
    static inline std::string origin_to_string(DataOrigin origin) {
        if (origin == DataOrigin::System) return "SYSTEM";
        if (origin == DataOrigin::Manual) return "MANUAL";
        return "AUTO";
    }
    static inline DataOrigin string_to_origin(const std::string& str) {
        if (str == "SYSTEM") return DataOrigin::System;
        if (str == "MANUAL") return DataOrigin::Manual;
        return DataOrigin::Auto;
    }

    static inline std::vector<std::string> split(const std::string& str, char delimiter = ',') {
        std::vector<std::string> result;
        std::stringstream ss(str);
        std::string item;
        while (std::getline(ss, item, delimiter)) {
            result.push_back(item);
        }
        return result;
    }
    static inline std::string join(const std::vector<std::string>& vec, const std::string& delimiter = ",") {
        if (vec.empty()) return "";
        std::string result = vec[0];
        for (size_t i = 1; i < vec.size(); ++i) {
            result += delimiter + vec[i];
        }
        return result;
    }
    // strip_quotes(sv)
    //      "hello" -> hello
    //      'hello' -> hello
    //      "'hello'" -> hello
    //      "" or " -> empty
    static inline std::string strip_quotes(const std::string_view sv, std::string_view chars = "\"'") {
        const auto start = sv.find_first_not_of(chars);
        if (start == std::string_view::npos) {
            return {};
        }
        const auto end = sv.find_last_not_of(chars);
        return std::string(sv.substr(start, end - start + 1));
    }
    // unwrap_matching_quote(s, '"')
    //      "hello" -> hello
    //      'hello' -> 'hello' (not changed)
    static inline void unwrap_matching_quote(std::string& s, char q) {
        if (s.size() >= 2 && s.front() == q && s.back() == q) {
            s.pop_back();
            s.erase(s.begin());
        }
    }
    static inline void ltrim(std::string &s) {
        s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) {
                    return !std::isspace(ch); }));
    }
    static inline void rtrim(std::string &s) {
        s.erase(std::find_if(s.rbegin(), s.rend(), [](unsigned char ch) {
                    return !std::isspace(ch); }).base(), s.end());
    }
    static inline void trim(std::string &s) {
        ltrim(s);
        rtrim(s);
    }

    struct CompleteInfo {
        enum class Type {
            None,
            ParamList,          // sub-command or parameter list
            OptShort,           // short option list "-abcde"
            OptLong,            // long option list "abc,def,ghi"
            ScanDir,            // scan directory files
            FindCmd,            // scan executable command from PATH
        } type;
        static std::string nameof(Type t) {
            std::string s
                = (t == Type::ParamList) ? "LIST"
                : (t == Type::OptShort) ? "OPTS"
                : (t == Type::OptLong) ? "OPTL"
                : (t == Type::ScanDir) ? "FILE"
                : (t == Type::FindCmd) ? "EXEC"
                : "NONE";
            return s;
        }
        static Type typeof(const std::string &name) {
            Type t
                = (name == "LIST") ? Type::ParamList
                : (name == "OPTS") ? Type::OptShort
                : (name == "OPTL") ? Type::OptLong
                : (name == "FILE") ? Type::ScanDir
                : (name == "EXEC") ? Type::FindCmd
                : Type::None;
            return t;
        }
        std::string hint;
        std::vector<std::string> list;

        std::string to_string() const {
            std::stringstream ss;
            ss << this->nameof(this->type)
                << ",\"" << strip_quotes(this->hint) << "\"";
            for (auto item : this->list) {
                ss << "," << item;
            }
            ss.flush();
            return ss.str();
        }
        struct CompleteInfo & from_string(const std::string &s) {
            std::vector<std::string> v = split(s);
            size_t n = 0;
            std::string word;
            word = (n < v.size()) ? v[n] : ""; n++;
            this->type = typeof(word);
            this->hint = (n < v.size()) ? v[n] : ""; n++;
            if (n < v.size()) {
                this->list.assign(v.begin() + n, v.end());
            }
            return *this;
        }
    };

    struct Command {
        std::string name;
        struct {
            long long last_executed = 0;
            int execute_count = 0;
            CuiPrompt::DataOrigin origin = CuiPrompt::DataOrigin::Auto;
            std::string color_name = "DEFAULT";
        } attr;
        std::vector<struct CompleteInfo> vinfo;
        struct CompleteInfo *get_pinfo(const std::string &line) {
            struct CuiPrompt::CompleteInfo *pinfo = nullptr;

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

            bool is_next_word_head = (last_space_pos == (line.size()-1)) ? true : false; // 次の単語の先頭？
            // 候補の位置(index), words[0]はコマンド名、words[1]以降が引数
            // 候補リストのインデックスは、現在のカーソル位置が単語の途中なのか、単語間の空白文字直後かで異なる
            ssize_t next_word_index = (is_next_word_head) ? (words.size()-1) : (words.size()-2); // 補完単語候補リストのインデックス

            if (last_space_pos == std::string::npos) {
                // 1st word
                if (line != this->name) {
                    return nullptr;
                }
            }
            if (this->vinfo.empty()) {
                pinfo = nullptr;
            } else if (next_word_index < 0) {
                pinfo = &this->vinfo[0];
            } else if (next_word_index < (ssize_t)this->vinfo.size()) {
                pinfo = &this->vinfo[next_word_index];
            }
            return pinfo;
        }
    };
    // 追加・上書き用ヘルパー関数
    static inline void add_or_update(std::vector<Command>& dict, Command cmd) {
        auto it = std::find_if(dict.begin(), dict.end(),
                [&](const Command& c) { return c.name == cmd.name; });

        if (it != dict.end()) {
            *it = std::move(cmd); // 既存の要素を新しいもので上書き
        } else {
            dict.push_back(std::move(cmd)); // 新規追加
        }
    }
    static inline void unique(std::vector<Command>& dict, bool keep_latest=true) {
        // 後ろから前へ（rbegin -> rend）安定ソートすることで、
        // 同じ name なら「より新しい（後ろにあった）要素」が先にくるようにする
        if (keep_latest) {
            std::stable_sort(dict.rbegin(), dict.rend(),
                    [](const Command& a, const Command& b) {
                    return a.name < b.name;
                    });
        }

        // 隣接する重複を削除（最初に見つかった＝最新の要素だけ残る）
        auto last = std::unique(dict.begin(), dict.end(),
                [](const Command& a, const Command& b) {
                return a.name == b.name;
                });
        dict.erase(last, dict.end());

        // a->z
        std::sort(dict.rbegin(), dict.rend(),
                [](const Command& a, const Command& b) {
                return a.name > b.name;
                });
    }

    class Dictionary {
    public:
    std::vector<Command> dict;

    // 外部ファイル(TSV)から辞書を読み込む
    std::vector<Command> load(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) return dict;

        std::string line;
        while (std::getline(file, line)) {
            if (line.empty() || line.rfind("#", 0) == 0) continue;

            std::stringstream ss(line);
            std::string word;
            std::vector<std::string> v;
            std::string name, time_str, count_str, origin_str, color_str;
            std::string file_comp_str, hint;

            if (!std::getline(ss, name, '\t')) continue;
            std::getline(ss, word, '\t');

            v = split(word);
            size_t n = 0;
            time_str = (n < v.size()) ? v[n] : ""; n++;
            long long timestamp = time_str.empty() ? get_current_timestamp() : std::stoll(time_str);
            count_str = (n < v.size()) ? v[n] : ""; n++;
            int count = count_str.empty() ? 0 : std::stoi(count_str);
            origin_str = (n < v.size()) ? v[n] : ""; n++;
            color_str = (n < v.size()) ? v[n] : ""; n++;

            Command cmd{name
                , {timestamp, count, string_to_origin(origin_str), color_str}
            };
            std::string sub;
            while (std::getline(ss, sub, '\t')) {
                if (!sub.empty()) {
                    struct CompleteInfo info;
                    info.from_string(sub);
                    cmd.vinfo.push_back(info);
                }
            }
            dict.push_back(cmd);
        }
        return dict;
    }

    void save(const std::string& filename
            , const long long threshold_score=60*60*24*7 // 60秒 * 60分 * 24時 * 7日 = 1週間
            , bool show_message=false
            ) {
        std::ofstream file(filename);
        if (!file.is_open()) return;

        long long now = get_current_timestamp();

        if (show_message) std::cout << "\"" << filename << "\":" << std::endl;

        if (threshold_score > 0) {
            if (show_message) std::cout << "  Performing data cleansing...";
            dict.erase(
                std::remove_if(dict.begin(), dict.end(), [&](const Command& cmd) {
                    if (cmd.attr.origin == DataOrigin::System) return false;
                    if (cmd.attr.origin == DataOrigin::Manual && cmd.attr.execute_count == 0) return false;
                    long long threshold = (cmd.attr.origin == DataOrigin::Manual)
                    ? threshold_score * 10
                    : threshold_score;
                    long long elapsed = now - cmd.attr.last_executed;
                    long long score = elapsed / (cmd.attr.execute_count > 0 ? cmd.attr.execute_count : 1);
                    if (score > threshold) {
                        if (show_message) {
                            std::cout << "-> Automatic deletion: [" << cmd.name << "]"
                                      << " (Origin: " << origin_to_string(cmd.attr.origin) << ")" << std::endl;
                        }
                        return true;
                    }
                    return false;
                    }),
                dict.end()
                );
            if (show_message) std::cout << " done." << std::endl;
        }

        for (const auto& cmd : dict) {
            file << cmd.name;

            file // attr
                << "\t" << cmd.attr.last_executed
                << "," << cmd.attr.execute_count
                << "," << origin_to_string(cmd.attr.origin)
                << "," << ((cmd.attr.color_name.empty()) ? "DEFAULT" : cmd.attr.color_name)
                ;

            // vinfo
            for (auto info : cmd.vinfo) {
                std::string s = info.to_string();
                file << "\t" << s;
            }
            file << std::endl;
        }
    }

    // 管理コマンド群の処理
    bool manage(const std::vector<std::string>& args) {
        if (args.size() < 1) return false;
        const std::string &action = args[0];
        // :list コマンド
        if (action == "list") {
            std::cout << std::endl << std::left
                << std::setw(12) << "Command"
                << std::setw(20) << "Origin,Count,Color"
                << "Type,Hints,List"
                << std::endl;
            std::cout << std::string(60, '-') << std::endl;
            for (const auto& cmd : dict) {
                std::string attr
                    = origin_to_string(cmd.attr.origin)
                    + std::string(",") + std::to_string(cmd.attr.execute_count)
                    + std::string(",") + ((cmd.attr.color_name.empty()) ? "DEFAULT" : cmd.attr.color_name)
                    ;
                std::cout << std::left
                    << std::setw(12) << cmd.name
                    << std::setw(20) << attr
                    ;
                for (auto info : cmd.vinfo) {
                    std::cout << " " << info.to_string();
                }
                std::cout << std::endl;
            }
            std::cout << std::endl;
            return true;
        } else if ((action == "del") && (args.size() > 1)) { // :del コマンド
            const std::string &target = args[1];
            auto it = std::find_if(dict.begin(), dict.end(), [&](const Command& c){ return c.name == target; });
            if (it != dict.end()) {
                if (it->attr.origin == DataOrigin::System) std::cout << "-> [Error]: System commands cannot be deleted." << std::endl;
                else { dict.erase(it); std::cout << "-> [Manual deletion successful]: Removed '" << target << "' from the dictionary." << std::endl; }
            } else {
                std::cout << "-> [Error]: '" << target << "' is not in the dictionary." << std::endl;
            }
            return true;
        } else if ((action == "set") && (args.size() > 1)) { // :set コマンド
            const std::string &name = args[1];
            if (!name.empty()) {
                Command new_cmd{name
                    , {get_current_timestamp(), 0, DataOrigin::Manual, ""}
                };
                struct CompleteInfo info;
                for (size_t i=2; i<args.size(); i++) {
                    std::string sub = CuiPrompt::strip_quotes(args[i]);
                    if (!sub.empty()) {
                        info.from_string(sub);
                        new_cmd.vinfo.push_back(info);
                    }
                }
                auto it = std::find_if(dict.begin(), dict.end()
                        , [&](const Command& c){ return c.name == name; });
                if (it != dict.end()) *it = new_cmd;
                else dict.push_back(new_cmd);
                std::cout << "-> [Manual registration successful]: "
                    << name << " (" << CompleteInfo::nameof(info.type)
                    << " completion)" << std::endl;
            }
            return true;
        }
        return false;
    }
    bool add(const std::string &input) {
        // 通常コマンド実行時の「履歴登録」と「自動学習」
        // ユーザーがEnterを押した正常な入力を、ネイティブ履歴バッファに入れる
        std::stringstream ss(input);
        std::string first, second;
        ss >> first >> second;
        std::set<std::string> exclude_list = {"cd", "cat", "rm", "vi", "nano", "less", "ls"};
        auto it = std::find_if(dict.begin(), dict.end()
                , [&](const Command& c){ return c.name == first; });
        if (it == dict.end()) {
            Command new_cmd{first
                , {get_current_timestamp(), 1, DataOrigin::Auto, ""}
            };
            if (!second.empty()) {
                struct CompleteInfo info = {CompleteInfo::Type::ParamList, " <param>", };
                info.list.push_back(second);
                new_cmd.vinfo.push_back(info);
            }
            dict.push_back(new_cmd);
        } else {
            it->attr.execute_count++;
            it->attr.last_executed = get_current_timestamp();
            if ((it->attr.origin == CuiPrompt::DataOrigin::Auto)
                    && (exclude_list.find(first) == exclude_list.end())
                    && !second.empty()
               ) {
                if (it->vinfo.empty()) {
                    struct CompleteInfo info = {CompleteInfo::Type::ParamList, " <param>", };
                    info.list.push_back(second);
                } else {
                    struct CompleteInfo &info = it->vinfo[0];
                    info.list.push_back(second);
                }
            }
        }
        return false;
    }
    };

    // 各ライブラリの独自型はここには書かない（インクルードもしない）
    struct CuiPromptData {
        int id;
        std::string lib_name;
    };

    class CuiPromptInterface {
    public:
        std::string lib_name;
        std::string dictionary_file;
        std::string history_file;
        CuiPrompt::Dictionary command_dictionary;
    public:
        std::string PSx = "$ ";
    public:
        CuiPromptInterface() {
            // this->PSx = "$ ";
        }
        virtual ~CuiPromptInterface() = default;

        // 共通化された操作
        virtual void Execute(const CuiPromptData& data) = 0;
        virtual int init(const char *dict_file, const char *hist_file) {
            // 辞書と履歴ファイルのパス
            this->dictionary_file = dict_file;
            this->history_file = hist_file;
            // std::cout << "dictionary=" << this->dictionary_file << std::endl;
            // std::cout << "history=" << this->history_file << std::endl;

#if 0 // defined(__DEBUG__)
#if 0
            this->command_dictionary.load(dict_file, true);
            if (this->command_dictionary.dict.empty())
#endif
            { // dummy commands for color and hint test
                long long now = CuiPrompt::get_current_timestamp();
                this->command_dictionary.dict.push_back({"help"
                        , {now, 10, CuiPrompt::DataOrigin::Manual, "GREEN"}
                        , { {CompleteInfo::Type::ParamList, " <sub-command>", {"commands", "version", "license"} }, }
                        }
                        );
                this->command_dictionary.dict.push_back({"exit"
                        , {now, 1, CuiPrompt::DataOrigin::Manual, "RED"}
                        , { {CompleteInfo::Type::None, "", {} }, }
                        }
                        );

                std::vector<std::string> initial_file_cmds = {
                    "cd", "cat", "rm", "vi", "nano", "less", "ls"
                };
                for (const auto& fcmd : initial_file_cmds) {
                    this->command_dictionary.dict.push_back({fcmd
                            , {now, 5, CuiPrompt::DataOrigin::Manual, ""}
                            , { {CompleteInfo::Type::ScanDir, " <path>", {} }, }
                            }
                            );
                }
            }
#endif
            this->command_dictionary.load(dict_file);
            unique(this->command_dictionary.dict);
            return 0;
        }
        virtual int end(void) = 0;
        virtual int get_line(std::string &s) = 0;
        bool dictionary_manage(const std::vector<std::string>& args) {
            bool status = this->command_dictionary.manage(args);
            return status;
        }
        bool dictionary_add(const std::string &input) {
            bool status = this->command_dictionary.add(input);
            return status;
        }
        int dictionary_save(void) {
            // 辞書ファイルの保存
            this->command_dictionary.save(this->dictionary_file);
            return 0;
        }
        virtual int history_add(const std::string &input) = 0;
        virtual int history_save(void) = 0;
        virtual int usage(bool detail_hist=true, bool detail_dict=false) = 0;
    };

    // 実行時に切り替えるためのファクトリー関数
    enum class LibraryType {
        LibUnknown = -1,
        LibStd,
        LibEdit,
        LibLinenoise,
        LibReplxx,
    };

    std::unique_ptr<CuiPromptInterface> CreateLibrary(LibraryType type);
};

