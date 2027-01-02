#pragma once
#ifndef UTIL_EXEC_HPP
#define UTIL_EXEC_HPP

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
#include <wordexp.h>
#include <unistd.h>

namespace util {

// This function using execv() instead of execvp() nor execvpe()
//              1st argument                PATH    envp
// execv()      absolute or relative path   no      inherit
// execvp()     filename or path            yes     inherit
// execvpe()    filename or path            yes     specify
static inline int exec_vs(const std::vector<std::string>& args, const std::string &pathname={}) {
    if (args.empty()) return 0;

    int r = -1;
    {
        std::vector<char*> c_args;
#if 0
        for (const auto& s : args) {
            // `const_cast` is necessary due to the `execv` signature (`char* const*`)
            c_args.push_back(const_cast<char*>(s.c_str()));
            std::cout << __func__ << ":" << __LINE__ << " "
                << "c_args.size()=" << c_args.size() << " " << c_args[c_args.size()-1] << std::endl;
        }
#else
        //
        // Quote Removal (from POSIX spec)
        //
  #if 0
        std::string cmd = [&args]() {
            std::string res;
            for (size_t i = 0; i < args.size(); ++i) {
                if (i > 0) res += ' ';
                res += args[i];
            }
            return res;
        }();

        wordexp_t p;
        // WRDE_NOCMD: Prohibit command substitution using $(...) or `...` (security measure)
        // WRDE_SHOWERR: Output errors to standard error
        int ret = wordexp(cmd.c_str(), &p, WRDE_NOCMD | WRDE_SHOWERR);
        if (ret != 0) {
            EOUT << "cannot parse command arguments" << std::endl;
            return 1;
        }

        for (size_t i = 0; i < p.we_wordc; ++i) {
            c_args.push_back(p.we_wordv[i]);
        }
  #else
        wordexp_t p{};
        bool initialized = false;

        // Escapes only whitespace characters (spaces and tabs) outside of quotes using a backslash
        auto escapeUnquotedSpaces = [](const std::string& input) -> std::string {
            std::string result;
            result.reserve(input.size() + 8);
            bool in_single = false;
            bool in_double = false;

            for (size_t i = 0; i < input.size(); ++i) {
                char c = input[i];

                // Pass escape characters through as-is and skip the check for the next character
                if (c == '\\' && !in_single) {
                    result += c;
                    if (i + 1 < input.size()) {
                        result += input[++i];
                    }
                    continue;
                }

                if (c == '\'' && !in_double) {
                    in_single = !in_single;
                    result += c;
                    continue;
                }

                if (c == '"' && !in_single) {
                    in_double = !in_double;
                    result += c;
                    continue;
                }

                // Escape whitespace characters outside of quotes
                if (!in_single && !in_double && std::isspace(static_cast<unsigned char>(c))) {
                    result += '\\';
                }

                result += c;
            }
            return result;
        };

        for (const auto& arg : args) {
            // Escape spaces outside of quotes before passing to wordexp
            std::string safe_arg = escapeUnquotedSpaces(arg);

            // Use standard flags for the first call;
            int flags = WRDE_NOCMD | WRDE_SHOWERR;
            if (initialized) {
                // add WRDE_APPEND for subsequent calls
                flags |= WRDE_APPEND;
            }

            int ret = wordexp(safe_arg.c_str(), &p, flags);
            if (ret != 0) {
                EOUT << "cannot parse argument \"" << arg << "\"" << std::endl;
                if (initialized) {
                    wordfree(&p);
                }
                return 1;
            }
            initialized = true;
        }

        if (initialized) {
            for (size_t i = 0; i < p.we_wordc; ++i) {
                c_args.push_back(p.we_wordv[i]);
            }
        }
  #endif
#endif
        c_args.push_back(nullptr); // end of arguments sentinel

#if 0 // DEBUG ONLY
#define DOUT std::cout << __func__ << ":" << __LINE__ << " "
        DOUT << "pathname=" << pathname.c_str() << std::endl;
        DOUT << "args.size()=" << args.size() << std::endl;
        for (size_t i = 0; i < args.size(); ++i) {
            DOUT << "args[" << i << "] = " << args[i] << std::endl;
        }
        DOUT << "c_args.size()=" << c_args.size() << std::endl;
        for (size_t i = 0; i < c_args.size(); ++i) {
            DOUT << "c_args[" << i << "] = " << ((c_args[i]!=nullptr) ? c_args[i] : "(nullptr)") << std::endl;
        }
#endif

        if (pathname.empty()) {
            r = ::execv(c_args[0], c_args.data());
        } else {
            r = ::execv(pathname.c_str(), c_args.data());
        }
    }
    // if execv succeeds, this point is not reached.

    // fallback to execute by bash
    {
        std::vector<char*> c_args;
        const char *sh = "/bin/bash";
        c_args.push_back(const_cast<char*>(sh));
        for (const auto& s : args) {
            // `const_cast` is necessary due to the `execv` signature (`char* const*`)
            c_args.push_back(const_cast<char*>(s.c_str()));
        }
        c_args.push_back(nullptr); // end of arguments sentinel
        r = ::execv(c_args[0], c_args.data()); // cannot support `pathname`
    }

    perror("execv failed");
    return r;
}

// split line's buffer (destructive function)
// prepare to call `::execv(c_args[0], c_args.data());`
// [in,out] line    buffer will be modified
// [in]     delim   delimiter
// [in,out] c_args  destination
static inline int split_line(std::string &line, char delim, std::vector<char*> &c_args) {
    int ret = 0;
    bool in_word = false;
    for (size_t i=0; i<line.size(); ++i) {
        if (line[i] == delim) {
            line[i] = '\0';
            in_word = false;
        } else {
            if (!in_word) {
                c_args.push_back(&line[i]);
                in_word = true;
                ret++;
            }
        }
    }
    if (!c_args.empty()) {
        c_args.push_back(nullptr); // end of arguments sentinel
    }
    return ret;
}
static inline std::vector<std::string_view> split_string_view(std::string_view sv, const char* delims) {
    std::vector<std::string_view> result;
    size_t start = 0;
    size_t end = sv.find_first_of(delims);

    while (end != std::string_view::npos) {
        result.push_back(sv.substr(start, end - start));
        start = end + 1;
        end = sv.find_first_of(delims, start);
    }
    result.push_back(sv.substr(start));
    return result;
}

static inline std::vector<std::string_view> split_string_view(std::string_view sv, char delim) {
    std::vector<std::string_view> result;
    size_t start = 0;
    size_t end = sv.find(delim);

    while (end != std::string_view::npos) {
        result.push_back(sv.substr(start, end - start));
        start = end + 1;
        end = sv.find(delim, start);
    }
    result.push_back(sv.substr(start));
    return result;
}

static inline std::vector<std::string_view> split_path(std::string_view path_view) {
    return split_string_view(path_view, ':');
}

static inline std::string find_exec_path(const std::string &cmd) {
    if (cmd.empty()) return {};
    if (cmd[0] == '/' || cmd[0] == '.') {
        XOUT(xout_debug) << "cmd=" << cmd << std::endl;
        std::filesystem::path p(cmd);
        if (p.is_absolute()) {
            XOUT(xout_debug) << "absolute" << std::endl;
        } else if (p.is_relative()) {
            XOUT(xout_debug) << "relative" << std::endl;
        }
        std::string abs_path = std::filesystem::absolute(p).string();
        XOUT(xout_debug) << "abs_path=" << abs_path << std::endl;
        if (::access(abs_path.c_str(), R_OK|X_OK) == 0) {
            std::filesystem::path p2(abs_path);
            std::string clean_path = std::filesystem::canonical(p2).string();
            XOUT(xout_debug) << "clean_path=" << clean_path << std::endl;
            return clean_path;
        }
    } else {
        const char* env_p = std::getenv("PATH");
        if (!env_p) return {};
        std::vector<std::string_view> paths = split_path(env_p);
        for (auto p : paths) {
            XOUT(xout_debug) << "p=" << p << std::endl;
            std::string s(p);
            s += "/" + cmd;
            XOUT(xout_debug) << "s=" << s << std::endl;
            if (::access(s.c_str(), R_OK|X_OK) == 0) {
                return s;
            }
        }
    }
    return {};
}

static inline int spawn_vs(const std::vector<std::string>& args
        , pid_t &cpid, bool wait_child
        , const std::string &pathname={}) {
    int status = 0;
    if (args.empty()) return -1;

    pid_t pgid = getpgrp();
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork failed");
        return -1;
    } else if (pid == 0) {
        // child process
        setpgid(0, 0);
        signal(SIGINT, SIG_DFL);
        signal(SIGTSTP, SIG_DFL);

        status = exec_vs(args, pathname);
        if (status == 1) { // parse argument failed
            exit(1);
        } else if (status == -1) { // execv failed
            exit(1);
        }
    } else {
        // parent process
        cpid = pid;
        setpgid(pid, pid);
        tcsetpgrp(STDIN_FILENO, pid);

        if (wait_child) {
            // To catch Ctrl-Z, we must use waitpid(2) instead of wait(2)
            // wait(&status);
            waitpid(pid, &status, WUNTRACED);
        }

        tcsetpgrp(STDIN_FILENO, pgid);
    }
    return status;
}

}; // namespace util

#endif // UTIL_EXEC_HPP
