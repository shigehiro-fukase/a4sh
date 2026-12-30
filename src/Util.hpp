#pragma once
#ifndef UTIL_HPP
#define UTIL_HPP

#include <stdint.h>
#include <cstring>
#include <string>
#include <string_view>
#include <algorithm>
#include <cctype>
#include <iostream>
#include <filesystem>
#include <vector>
#include <chrono>
#include <unistd.h>
#include <limits.h>
#include <sys/wait.h>
#include <features.h>
#include <pwd.h> // getpwnam()

#include "InputOutput.hpp"
#include "UtilRestart.hpp"
#include "UtilTime.hpp"
#include "UtilExec.hpp"

namespace util {

#if __cplusplus >= 202002L || (defined(_MSVC_LANG) && _MSVC_LANG >= 202002L)
#define UTIL_CXX20_AVAILABLE 1
#elif __cplusplus >= 201703L
#define UTIL_CXX20_AVAILABLE 0
#define UTIL_CXX17_AVAILABLE 1
#else
#warning "C++ Version too old"
#define UTIL_CXX20_AVAILABLE 0
    #define UTIL_CXX17_AVAILABLE 0
#endif

#define TRIM_CHARS " \t\n\r\v\f"

inline std::string_view ltrimmed(std::string_view sv, const std::string &trim_chars=TRIM_CHARS) {
    const auto start = sv.find_first_not_of(trim_chars);
#if UTIL_CXX20_AVAILABLE
    if (start != std::string_view::npos) {
        sv.remove_prefix(start);
    } else {
        return "";
    }
    return sv;
#elif UTIL_CXX17_AVAILABLE
    if (start == std::string_view::npos) {
        return "";
    }
    return sv.substr(start);
#else
    #error "C++ Version too old"
#endif
}

inline std::string_view rtrimmed(std::string_view sv, const std::string &trim_chars=TRIM_CHARS) {
    const auto end = sv.find_last_not_of(trim_chars);
#if UTIL_CXX20_AVAILABLE
    if (end != std::string_view::npos) {
        sv.remove_suffix(sv.size() - 1 - end);
    } else {
        return "";
    }
    return sv;
#elif UTIL_CXX17_AVAILABLE
    if (end == std::string_view::npos) {
        return "";
    }
    return sv.substr(0, end + 1);
#else
    #error "C++ Version too old"
#endif
}

inline std::string_view trimmed(std::string_view sv, const std::string &trim_chars=TRIM_CHARS) {
    const auto start = sv.find_first_not_of(trim_chars);
    if (start == std::string_view::npos) {
        return "";
    }
    const auto end = sv.find_last_not_of(trim_chars);
#if UTIL_CXX20_AVAILABLE
    sv.remove_prefix(start);
    sv.remove_suffix(sv.size() - 1 - end);
    return sv;
#elif UTIL_CXX17_AVAILABLE
    return sv.substr(start, end - start + 1);
#else
    #error "C++ Version too old"
#endif
}

inline constexpr std::string_view unquote(std::string_view s) noexcept {
    if (s.size() >= 2) {
        char first = s.front();
        char last = s.back();
        if ((first == '"' || first == '\'') && first == last) {
            return s.substr(1, s.size() - 2);
        }
    }
    return s;
}

#undef UTIL_CXX20_AVAILABLE
#undef UTIL_CXX17_AVAILABLE
#undef TRIM_CHARS

static inline std::string expand_escapes(std::string &str) {
    size_t pos = 0;

    while ((pos = str.find("\\", pos)) != std::string::npos) {
        // '\\' is the end of string
        if (pos + 1 >= str.length()) {
            break;
        }

        char next_char = str[pos + 1];

        // Base-16 escape (ex: \x1b)
        if (next_char == 'x' || next_char == 'x') {
            size_t len = 2; // "\x" 2-digits
                            // next char is one of base-16 chars (0-9, a-f, a-f)
                            // (max 2, "\xxx")
            while (pos + len < str.length() && 
                    std::isxdigit(static_cast<unsigned char>(str[pos + len])) && 
                    len <= 3) {
                len++;
            }

            if (len > 2) { // at least one hexadecimal digit
                std::string hex_digits = str.substr(pos + 2, len - 2);
                try {
                    int ascii_code = std::stoi(hex_digits, nullptr, 16); // base-16
                    str.replace(pos, len, 1, static_cast<char>(ascii_code));
                    pos += 1;
                    continue;
                } catch (...) {}
            }
            pos += len;
        }
        // Base-8 escape (ex: \033 , \12)
        else if (std::isdigit(static_cast<unsigned char>(next_char))) {
            size_t len = 1; // "\\"
            while (pos + len < str.length() && 
                    std::isdigit(static_cast<unsigned char>(str[pos + len])) && 
                    len <= 3) { // max 3 digits
                len++;
            }

            std::string octal_digits = str.substr(pos + 1, len - 1);
            try {
                int ascii_code = std::stoi(octal_digits, nullptr, 8); // base-8
                str.replace(pos, len, 1, static_cast<char>(ascii_code));
                pos += 1;
                continue;
            } catch (...) {}
            pos += len;
        }
        // Other generic escapes (ex: \n, \t, \e)
        else {
            char actual_char = '\0';
            bool matched = true;

            switch (next_char) {
            case 'e': case 'E': actual_char = '\x1b'; break;    // ESC
            case 'n': actual_char = '\n'; break;                // LF
            case 't': actual_char = '\t'; break;                // TAB
            case 'r': actual_char = '\r'; break;                // CR
            case 'a': actual_char = '\a'; break;                // Bell
            case 'b': actual_char = '\b'; break;                // BS
            case 'f': actual_char = '\f'; break;                // FF
            case '\\': actual_char = '\\'; break;               // Backslash
            case '\'': actual_char = '\''; break;               // Single-quote
            case '\"': actual_char = '\"'; break;               // Double-quote
            default:   matched = false;   break;                // others (ex: \h , \u , etc)
            }

            if (matched) {
                // replace 2-digits to 1 ("\\n" -> '\n')
                str.replace(pos, 2, 1, actual_char);
                pos += 1;
            } else {
                // un-matched token (\u , \w , etc)
                pos += 2;
            }
        }
    }
    return str;
}

static inline std::string expand_term_escapes(std::string &str) {
    size_t p = 0;
    while ((p = str.find("\\[")) != std::string::npos) str.erase(p, 2);
    while ((p = str.find("\\]")) != std::string::npos) str.erase(p, 2);
    return expand_escapes(str);
}

static inline char *from_env(const char *name, char** value) {
    char *envp = getenv(name);
    if (envp && value) *value = envp;
    return envp;
}

static inline char *from_env(const char *name, std::string &value) {
    char *vp = nullptr;
    char *envp = from_env(name, &vp);
    if (envp && vp) value = vp;
    return envp;
}

#if defined(__GLIBC__)
  #if __GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 19) /* Glibc 2.19 or later: */
    #define HAS_GETWD ( (_XOPEN_SOURCE >= 500) && ! (_POSIX_C_SOURCE >= 200809L) \
                          || _DEFAULT_SOURCE )
  #elif __GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 12) /* Glibc 2.12 or later: */
    #define HAS_GETWD ( (_XOPEN_SOURCE >= 500) && ! (_POSIX_C_SOURCE >= 200809L) \
                          || _BSD_SOURCE )
  #elif __GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ < 12) /* older than Glibc 2.12 : */
    #define HAS_GETWD ( _BSD_SOURCE || _XOPEN_SOURCE >= 500 )
  #else
    #define HAS_GETWD 0
  #endif
#else // !defined(__GLIBC__)
 #define HAS_GETWD 0
#endif // __GLIBC__

static inline std::string get_cwd() {
    std::string cwd;
#if defined(_GNU_SOURCE)
    char *p = ::get_current_dir_name();
    if (p) {
        cwd = p;
        free(p);
    }
#elif (HAS_GETWD == 0)
    char *buf = NULL;
    size_t size = 0;
    char *p = getcwd(buf, size);
    if (p) {
        cwd = p;
        free(p);
    }
#elif // HAS_GETWD
    char buf[PATH_MAX +1];
    char *p = getwd(buf);
    if (p) {
        cwd = p;
    }
#endif
    return cwd;
}

static inline std::string get_current_path() {
    std::error_code ec;
    std::string cwd = std::filesystem::current_path(ec);
    if (ec) {
        cwd = get_cwd();
    }
    return cwd;
}

static inline std::filesystem::path resolve_user_path(const std::string& input_str, std::error_code& ec) {
    if (input_str.empty()) { // goto ${HOME}
        const char* home = std::getenv("HOME");
        return home ? std::filesystem::path(home) : std::filesystem::path();
    }

    if (input_str == "-") { // goto ${OLDPWD}
        const char* oldpwd = std::getenv("OLDPWD");
        if (!oldpwd) {
            ec = std::make_error_code(std::errc::no_such_file_or_directory);
            // std::cerr << "OLDPWD not exist" << std::endl;
            return std::filesystem::path();
        }
        return std::filesystem::path(oldpwd);
    }

    // Tilde expansion (~ or ~user)
    if (input_str[0] == '~') {
        if (input_str.size() == 1 || input_str[1] == '/') {
            // Self home dir (~/abc or ~)
            const char* home = std::getenv("HOME");
            if (!home) return std::filesystem::path();
            return (input_str.size() == 1)
                ? std::filesystem::path(home)
                : std::filesystem::path(home) / input_str.substr(2);
        } else {
            // Another user's home directory (~username/abc)
            size_t slash_pos = input_str.find('/');
            std::string username = (slash_pos == std::string::npos) 
                                   ? input_str.substr(1) 
                                   : input_str.substr(1, slash_pos - 1);
            
            // Get Linux user information
            struct passwd* pwd = ::getpwnam(username.c_str());
            if (!pwd) {
                ec = std::make_error_code(std::errc::no_such_file_or_directory);
                return std::filesystem::path(); // not found
            }
            
            std::filesystem::path home_path(pwd->pw_dir);
            if (slash_pos != std::string::npos) {
                home_path /= input_str.substr(slash_pos + 1);
            }
            return home_path;
        }
    }

    return std::filesystem::path(input_str);
}

static inline void update_oldpwd(const std::filesystem::path& previous_path) {
    ::setenv("OLDPWD", previous_path.c_str(), 1);
}

static inline bool change_directory(const std::string& path_str, bool physical_mode=false) {
    std::error_code ec;

    std::filesystem::path cwd = std::filesystem::current_path(ec);
    if (ec) {
        // std::cerr << "Could not get current directory: " << ec.message() << std::endl;
        return false;
    }

    std::filesystem::path target = resolve_user_path(path_str, ec);
    if (ec || (path_str.empty() && target.empty())) {
        // std::cerr << "Could not resolve path name" << std::endl;
        return false;
    }

    // Path normalization
    std::filesystem::path canonical_target;
    if (physical_mode) { // -P mode
        canonical_target = std::filesystem::canonical(target, ec);
    } else { // -L mode
        canonical_target = std::filesystem::weakly_canonical(target, ec);
    }
    if (ec) {
        // std::cerr << ec.message() << std::endl;
        return false;
    }

    // Equivalent to `int chdir(const char *path)`
    std::filesystem::current_path(canonical_target, ec);
    if (ec) {
        // std::cerr << "cd: " << target.string() << ": " << ec.message() << std::endl;
        return false;
    }

    update_oldpwd(cwd);
    return true;
}

// 文字列が正しいFD番号（整数）かどうかを例外を使わずに判定・変換する補助関数
// A helper function to determine whether a string represents a valid FD number (an integer)
// and to convert it, without using exceptions.
static inline bool parse_fd(const std::string& str, int& out_fd) {
    if (str.empty()) return false;

    char* endptr = nullptr;
    // Parse as a decimal integer
    long val = std::strtol(str.c_str(), &endptr, 10);

    // If endptr has not reached the end of the string, it means there are extraneous, non-numeric characters
    if (endptr == str.c_str() || *endptr != '\0') {
        return false;
    }

    // Check if the value falls within a realistic range for an FD (typically 0 to the system-defined upper limit)
    if (val < 0 || val > 65535) {
        return false;
    }

    out_fd = static_cast<int>(val);
    return true;
}

}; // namespace util

#endif // UTIL_HPP
