#pragma once
#ifndef RCFILES_HPP
#define RCFILES_HPP

#include <stdint.h>
#include <cctype>
#include <cstdio>
#include <csignal>
#include <string>
#include <vector>
#include <filesystem>

#include "a4sh/config.h"

extern std::string program_path;

namespace a4sh {

#ifndef APP_STEM_NAME
#define APP_STEM_NAME PROJECT_NAME
#endif // APP_STEM_NAME

    static inline bool find_rcfile(std::vector<std::string> &paths, struct options &opt) {
        bool b = false;
        const char* p = std::getenv("HOME");
        if (!p) return false;
        std::filesystem::path home(p);
        std::filesystem::path sys_profile = "/etc/" APP_STEM_NAME "_profile";
        std::filesystem::path usr_profile = home / "." APP_STEM_NAME "_profile";
        std::filesystem::path usr_login = home / "." APP_STEM_NAME "_login";
        std::filesystem::path usr_rc = home / "." APP_STEM_NAME "rc";
        std::filesystem::path exe_dir = std::filesystem::path(program_path).parent_path();
        std::filesystem::path exe_rc = exe_dir / "_" APP_STEM_NAME "rc";
        if (opt.login) {
            if (!opt.noprofile) {
                if (std::filesystem::exists(sys_profile)) {
                    paths.push_back(sys_profile.string());
                    b = true;
                }
            }
            if (!opt.noprofile && std::filesystem::exists(usr_profile)) {
                paths.push_back(usr_profile.string());
                b = true;
            } else if (std::filesystem::exists(usr_login)) {
                paths.push_back(usr_login.string());
                b = true;
            } else if (!opt.norc) {
                if (std::filesystem::exists(exe_rc)) {
                    paths.push_back(exe_rc.string());
                    b = true;
                }
                if (std::filesystem::exists(usr_rc)) {
                    paths.push_back(usr_rc.string());
                    b = true;
                }
            }
        } else if (!opt.norc) {
            if (std::filesystem::exists(exe_rc)) {
                paths.push_back(exe_rc.string());
                b = true;
            }
            if (std::filesystem::exists(usr_rc)) {
                paths.push_back(usr_rc.string());
                b = true;
            } else {
                std::filesystem::path cwd = util::get_current_path();
                usr_rc = cwd / "." APP_STEM_NAME "rc";
                paths.push_back(usr_rc.string());
                b = true;
            }
        }
        if (!opt.rcfile.empty()) {
            if (std::filesystem::exists(opt.rcfile)) {
                paths.push_back(opt.rcfile);
                b = true;
            }
        }
        return b;
    }

}; // namespace a4sh

#endif // RCFILES_HPP
