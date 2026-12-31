#pragma once

// OS・プラットフォームの判定
#define IS_OS_LINUX
/* #undef IS_OS_WINDOWS */
/* #undef IS_OS_MACOS */

// コンパイラの判定
#define IS_COMPILER_GCC
/* #undef IS_COMPILER_CLANG */
/* #undef IS_COMPILER_MSVC */

// バージョン情報の埋め込み
#define VERSION_STRING          "0.0.0.687"
#define VERSION_MAJOR           0
#define VERSION_MINOR           0
#define VERSION_PATCH           0
#define VERSION_TWEAK           687

#define GIT_COMMIT_HASH         "ca303ca77c20377f0eb24c1a1a6ee10a58f029cf"
#define GIT_COMMIT_HASH_SHORT   "ca303ca7"
#define GIT_COMMIT_DATE         "2026-12-31 20:49:27 +0900"
#define GIT_COMMIT_AUTHOR       "Shigehiro Fukase"
#define GIT_COMMIT_EMAIL        "shigehiro.fukase@gmail.com"
#define GIT_BRANCH_NAME         "dev"

// ビルドタイプとターゲット情報
#define TARGET_TRIPLET          "x86_64-linux-gnu"
#define BUILD_TYPE              "Release"

#define PROJECT_NAME            "a4sh"
#define PROJECT_DESCRIPTION     "a4sh (antlr4-shell), a shell program that uses ANTLR4 for parsing."
#define PROJECT_HOMEPAGE_URL    ""
#define PROJECT_SPDX_LICENSE    ""
#define PROJECT_COMPAT_VERSION  ""

#define PROJECT_SOURCE_DIR      "/home/user/src/fks/lang/repla4//a4sh"
#define PROJECT_BINARY_DIR      "/home/user/src/fks/lang/repla4/build_release"
#define PROJECT_IS_TOP_LEVEL    "ON"

// 特定のシステムヘッダーや機能があるか
/* #undef HAVE_EPOLL */
#define HAVE_SYS_EPOLL_H
/* #undef HAVE_MEMFD_CREATE */

// 機能の有効・無効（#define の例） 0
#define ENABLE_MULTITHREADING 0


