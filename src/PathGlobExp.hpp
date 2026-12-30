#pragma once
#ifndef PATHGLOBEXP_HPP
#define PATHGLOBEXP_HPP

#include <iostream>
#include <vector>
#include <string>
#include <glob.h>
#include <wordexp.h>

static inline int path_glob(const std::string& path, std::vector<std::string> &results) {
    glob_t glob_result;

    // ワイルドカードを展開
    // 引数: (パターン, フラグ, エラーハンドラ, 結果の格納先)
    int return_value = glob(path.c_str(), GLOB_TILDE, nullptr, &glob_result);

    if (return_value == 0) {
        // マッチしたパスを vector に詰め替える
        for (size_t i = 0; i < glob_result.gl_pathc; ++i) {
            results.push_back(glob_result.gl_pathv[i]);
        }
    } else if (return_value == GLOB_NOMATCH) {
        // std::cerr << "マッチするファイルが見つかりませんでした。" << std::endl;
    } else {
        // std::cerr << "glob エラーが発生しました。" << std::endl;
    }

    // メモリを解放
    globfree(&glob_result);

    return return_value;
}

static inline int path_wordexp(const std::string& path, std::vector<std::string> &results) {
    wordexp_t p;

    // WRDE_UNDEF: 定義されていない環境変数があったらエラーにする
    // WRDE_NOCMD: $(command) のようなコマンド置換を禁止する（セキュリティ対策）
    int result = wordexp(path.c_str(), &p, WRDE_NOCMD | WRDE_UNDEF);

    if (result == 0) {
        // 展開成功：スペースで分割され、グロブ展開された結果が p.we_wordv に入る
        for (size_t i = 0; i < p.we_wordc; ++i) {
            results.push_back(p.we_wordv[i]);
        }
    } else {
        // エラー処理（WRDE_BADVAL: 環境変数未定義, WRDE_CMDSUB: コマンド置換検知など）
        // std::cerr << "展開エラー（コード: " << result << "）が発生しました。\n";
    }

    // メモリ解放
    wordfree(&p);
    return result;
}

static inline int path_expand(const std::string& path, std::vector<std::string> results) {
    int result;
    std::vector<std::string> vs;
    result = path_wordexp(path, vs);
    if (result == 0) {
        for (const auto& arg : vs) {
            int ret = path_glob(arg, vs);
            (void)ret;
        }
        results.insert(results.end(), vs.begin(), vs.end());
    }
    return result;
}
#endif // PATHGLOBEXP_HPP

