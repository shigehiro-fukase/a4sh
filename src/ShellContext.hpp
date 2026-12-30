#pragma once
#ifndef SHELLCONTEXT_HPP
#define SHELLCONTEXT_HPP

#include <stdint.h>
#include <cctype>
#include <cstdio>
#include <csignal>
#include <string>
#include <string_view>
#include <vector>
#include <memory>
#include <unordered_map>
#include <algorithm> // std::find_if
#include <optional>

#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>

#include "antlr4-runtime.h"
#include "a4shLexer.h"
#include "a4shParser.h"

#include "Util.hpp"
#include "CommandDesc.hpp"
#include "PipelineDesc.hpp"
#include "RcFiles.hpp"
#include "JobCtrl.hpp"
#include "Value.hpp"
#include "CuiPrompt.hpp"
#include "a4sh/config.h"

extern char **envirion;

extern int program_argc;
extern const char **program_argv;
extern std::string program_path;
extern const std::chrono::system_clock::time_point program_start_time;
extern const std::chrono::steady_clock::time_point program_steady_time;

namespace a4sh {

class ShellContext {
private:
    const char *default_IFS = " \t\n";
    const char *default_PS[5] = {
        "",
        "$ ", // PS1 primary prompt
        "> ", // PS2 secondary/continue prompt
        "#?", // PS3 selection prompt
        "+ ", // PS4 debug prompt
    };

public:
    JobCtrl jobctrl;

public:
    std::string IFS, PS1, PS2, PS3, PS4;
    unsigned PSn = 1;

    std::unique_ptr<CuiPrompt::CuiPromptInterface> cuiPrompt = nullptr;
    CuiPrompt::LibraryType cuiPromptType = CuiPrompt::LibraryType::LibUnknown;

    int exit_status = 0; // '$?' The exit status of the most recently executed command
    pid_t last_pid = 0; // '$!' PID of the most recent background command
    int last_status = 0;

    volatile sig_atomic_t REPL = 0;

    ShellContext() {
        IFS = default_IFS;
        PS1 = default_PS[1];
        PS2 = default_PS[2];
        PS3 = default_PS[3];
        PS4 = default_PS[4];
    }

    std::vector<std::string> rc_files_loaded;
    int load_rcfiles(int argc, const char **argv, struct options &opt) {
        int retval = 0;
        std::vector<std::string> rc_files;
        if (find_rcfile(rc_files, opt)) {
            std::vector<std::string> args(argv, argv + argc);
            for (auto file : rc_files) {
                std::ifstream ifs(file, std::ios::binary);
                std::string code;
                if (ifs && ::get_file(ifs, code)) {
                    retval = this->exec_source(code, args);
                    if (retval != 0) {
                        std::cerr << "Error: loading rc file: \"" << file << "\"" << std::endl;
                        return retval;
                    } else {
                        this->rc_files_loaded.push_back(file);
                    }
                }
            }
        }
        return retval;
    }

    void prepare_input(void) {
        util::from_env("IFS", IFS);
        util::from_env("PS1", PS1);
        util::from_env("PS2", PS2);
        util::from_env("PS3", PS3);
        util::from_env("PS4", PS4);

        util::expand_term_escapes(PS1);
        util::expand_term_escapes(PS2);
        util::expand_term_escapes(PS3);
        util::expand_term_escapes(PS4);
    }

    std::string get_PS(int psn=-1) {
        if (psn < 0) psn = this->PSn;
        return (psn == 1) ? this->PS1
            :  (psn == 2) ? this->PS2
            :  (psn == 3) ? this->PS3
            :  (psn == 4) ? this->PS4
            :  this->default_PS[0];
    }
    void set_PSn(unsigned psn) {
        this->PSn = psn;
        if (this->cuiPrompt) {
            this->cuiPrompt->PSx = get_PS();
        }
    }

    int cui_prompt_init(CuiPrompt::LibraryType type
            , std::optional<std::string> opt_dict = std::nullopt
            , std::optional<std::string> opt_hist = std::nullopt
            ) {
        this->cuiPrompt = CuiPrompt::CreateLibrary(type);
        if (this->cuiPrompt) {
            std::string dict, hist;
            std::string home;
            const char* p = std::getenv("HOME");
            if (p) home = p + std::string("/");
            if (!opt_dict.has_value()) {
                dict = home + ".a4sh_dictionary.tsv";
            } else {
                dict = opt_dict.value();
            }
            if (!opt_hist.has_value()) {
                hist = home + ".a4sh_history.txt";
            } else {
                hist = opt_hist.value();
            }
            int ret;
            ret = this->builtin_x_dict({"", "init"});
            if (ret < 0) return ret;
            ret = this->cuiPrompt->init(dict.c_str(), hist.c_str());
            if (ret < 0) return ret;
            this->cuiPromptType = type;
            return 0;
        }
        return -1;
    }

    std::unordered_map<std::string, ::Value> variables = {};
    ::Value getVariable(const std::string& name, bool search_env=true) {
        auto it = variables.find(name);
        if (it != variables.end()) {
            return it->second;
        } else if (search_env) {
            char *cstr = ::getenv(name.c_str());
            if (cstr) {
                return Value(std::string(cstr));
            }
        }
        return Value(std::string(""));
    }
    ::Value getLocalVariable(const std::string& name) {
        return getVariable(name, false);
    }

    std::unordered_map<std::string, std::string> aliases = {};

    struct builtin_func_t {
        func_ptr_t fn;
        std::vector<std::string> usage;
        std::string color_name;
        std::vector<struct CuiPrompt::CompleteInfo> vinfo;
    };

    bool cmd_is_alias(const std::string& name) {
        return (aliases.find(name) != aliases.end());
    }
    bool cmd_is_builtin(const std::string& name) {
        auto it = std::find_if(builtin_commands.begin(), builtin_commands.end(),
                [&name](const auto& pair) { return pair.first == name; }
                );
        return (it != builtin_commands.end());
    }
    bool cmd_is_file(const std::string& name, std::string *path_return=nullptr) {
        std::string path = util::find_exec_path(name);
        if (!path.empty()) {
            if (path_return) *path_return=path;
            return true;
        }
        return false;
    }
    enum CommandType cmd_type(const std::string& name, std::string *path_return=nullptr) {
        if (cmd_is_keyword(name)) {
            return CommandType::Keyword;
        } else if (cmd_is_alias(name)) {
            return CommandType::Alias;
        } else if (cmd_is_builtin(name)) {
            return CommandType::Builtin;
        } else if (cmd_is_file(name, path_return)) {
            return CommandType::File;
        }
        return CommandType::None;
    }


    // SHELL BUILTIN COMMANDS
    static const struct builtin_func_t& at(const std::vector<std::pair<std::string, const struct builtin_func_t>>& data, const std::string& key) {
        auto it = std::find_if(data.begin(), data.end(), [&key](const auto& pair) {
                return pair.first == key;
                });
        if (it == data.end()) {
            throw std::out_of_range("vector_at: key not found: " + key);
        }
        return it->second;
    }
    const std::vector<std::pair<std::string, const struct builtin_func_t>> builtin_commands = {
        { ":",          { &ShellContext::builtin_none,      { "[arguments]" },
                            "", { { CuiPrompt::CompleteInfo::Type::None, " [arguments]", {} }, },
                        },
        },
        { ".",          { &ShellContext::builtin_source,    { "filename [arguments]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::ScanDir, " <filename>", {} },
                                { CuiPrompt::CompleteInfo::Type::None, " [arguments]", {} },
                            },
                        },
        },
        { ":source",    { &ShellContext::builtin_source,    { "filename [arguments]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::ScanDir, " <filename>", {} },
                                { CuiPrompt::CompleteInfo::Type::None, " [arguments]", {} },
                            },
                        },
        },
        { ":alias",     { &ShellContext::builtin_alias,     { "[-p] [name[=value] ...]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "-p" } },
                                { CuiPrompt::CompleteInfo::Type::None, " [name[=value] ...]", {} },
                            },
                        },
        },
        { ":bg",        { &ShellContext::builtin_bg,        { "[jobspec ...]" },
                            "", { { CuiPrompt::CompleteInfo::Type::None, " [jobspec ...]", {} }, },
                        },
        },
        ////NOTSUP////  bind [-m keymap] [-lpsvPSVX]
        ////NOTSUP////  bind [-m keymap] [-q function] [-u function] [-r keyseq]
        ////NOTSUP////  bind [-m keymap] -f filename
        ////NOTSUP////  bind [-m keymap] -x keyseq:shell-command
        ////NOTSUP////  bind [-m keymap] keyseq:function-name
        ////NOTSUP////  bind [-m keymap] keyseq:readline-command
        ////NOTSUP////  bind readline-command-line
        ////NOTSUP////  break [n]
        ////NOTSUP////  builtin shell-builtin [arguments]
        ////NOTSUP////  caller [expr]
        { ":cd",        { &ShellContext::builtin_cd,        { "[-L|[-P [-e]] [-@]] [dir]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "-L","-P [-e] [-@]" } },
                                { CuiPrompt::CompleteInfo::Type::None, " [dir]", {} },
                            },
                        },
        },
        { ":command",   { &ShellContext::builtin_command,   { "[-pVv] command [arg ...]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "-pVv" } },
                                { CuiPrompt::CompleteInfo::Type::FindCmd, " command [arg ...]", {} },
                            },
                        }
        },
        ////NOTSUP////  compgen [option] [word]
        ////NOTSUP////  complete [-abcdefgjksuv] [-o comp-option] [-DEI] [-A action] [-G globpat] [-W wordlist]
        ////NOTSUP////           [-F function] [-C command] [-X filterpat] [-P prefix] [-S suffix] name [name ...]
        ////NOTSUP////  complete -pr [-DEI] [name ...]
        ////NOTSUP////  compopt [-o option] [-DEI] [+o option] [name]
        ////NOTSUP////  continue [n]
        ////NOTSUP////  declare [-aAfFgiIlnrtux] [-p] [name[=value] ...]
        ////NOTSUP////  typeset [-aAfFgiIlnrtux] [-p] [name[=value] ...]
        ////NOTSUP////  dirs [-clpv] [+n] [-n]
        ////NOTSUP////  disown [-ar] [-h] [jobspec ... | pid ... ]
        ////NOTSUP////  echo [-neE] [arg ...]
        ////NOTSUP////  enable [-a] [-dnps] [-f filename] [name ...]
        ////NOTSUP////  eval [arg ...]
        { ":exec",      { &ShellContext::builtin_exec,   { "[-cl] [-a name] [command [arguments]]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "-cl" } },
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "-a [name]" } },
                                { CuiPrompt::CompleteInfo::Type::FindCmd, " [command [arg ...]]", {} },
                            },
                        }
        },
        { ":exit",      { &ShellContext::builtin_exit,     { "[-f] [n]" },
                            "RED", {
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "-f" } },
                                { CuiPrompt::CompleteInfo::Type::None, " [n]", {} },
                            },
                        }
        },
        { ":export",    { &ShellContext::builtin_export,   { "[-fn] [name[=word]] ...", "-p" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "-fn","-p" } },
                                { CuiPrompt::CompleteInfo::Type::None, " [name[=word]]", {} },
                            },
                        },
        },
        ////NOTSUP////  fc [-e ename] [-lnr] [first] [last]
        ////NOTSUP////  fc -s [pat=rep] [cmd]
        ////NOTSUP////  fg [jobspec]
        ////NOTSUP////  getopts optstring name [arg ...]
        ////NOTSUP////  hash [-lr] [-p filename] [-dt] [name]
        { ":help",      { &ShellContext::builtin_help,      { "[-dms] [pattern]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "-dms" } },
                                { CuiPrompt::CompleteInfo::Type::None, " [pattern]", {} },
                            },
                        },
        },
        ////NOTSUP////  history [n]
        ////NOTSUP////  history -c
        ////NOTSUP////  history -d offset
        ////NOTSUP////  history -d start-end
        ////NOTSUP////  history -anrw [filename]
        ////NOTSUP////  history -p arg [arg ...]
        ////NOTSUP////  history -s arg [arg ...]
        ////NOTSUP////  jobs [-lnprs] [ jobspec ... ]
        ////NOTSUP////  jobs -x command [ args ... ]
        ////NOTSUP////  kill [-s sigspec | -n signum | -sigspec] [pid | jobspec] ...
        ////NOTSUP////  kill -l|-L [sigspec | exit_status]
        ////NOTSUP////  let arg [arg ...]
        ////NOTSUP////  local [option] [name[=value] ... | - ]
        ////NOTSUP////  logout Exit a login shell.
        ////NOTSUP////  mapfile [-d delim] [-n count] [-O origin] [-s count] [-t] [-u fd] [-C callback] [-c quantum] [array]
        ////NOTSUP////  readarray [-d delim] [-n count] [-O origin] [-s count] [-t] [-u fd] [-C callback] [-c quantum] [array]
        ////NOTSUP////  popd [-n] [+n] [-n]
        ////NOTSUP////  printf [-v var] format [arguments]
        ////NOTSUP////  pushd [-n] [+n] [-n]
        ////NOTSUP////  pushd [-n] [dir]
        ////NOTSUP////  pwd [-LP]
        // -> use /usr/bin/pwd
        ////NOTSUP////  read [-ers] [-a aname] [-d delim] [-i text] [-n nchars] [-N nchars] [-p prompt] [-t timeout] [-u fd] [name ...]
        ////NOTSUP////  readonly [-aAf] [-p] [name[=word] ...]
        ////NOTSUP////  return [n]
        { ":set",       { &ShellContext::builtin_set
                        , { "[-abefhkmnptuvxBCEHPT] [-o option-name] [--] [-] [arg ...]",
                            "[+abefhkmnptuvxBCEHPT] [+o option-name] [--] [-] [arg ...]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "[-+]abefhkmnptuvxBCEHPT" } },
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "-o option-name" } },
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "--","-" } },
                                { CuiPrompt::CompleteInfo::Type::None, " [arg ...]", {} },
                            },
                        },
        },
        ////NOTSUP////  shift [n]
        ////NOTSUP////  shopt [-pqsu] [-o] [optname ...]
        ////NOTSUP////  suspend [-f]
        ////NOTSUP////  test expr
        ////NOTSUP////  [ expr ]
        ////NOTSUP////  times  Print the accumulated user and system times for the shell and for processes run from the shell.
        ////NOTSUP////  trap [-lp] [[arg] sigspec ...]
        { ":type",      { &ShellContext::builtin_type,      { "[-aftpP] name [name ...]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "-aftpP" } },
                                { CuiPrompt::CompleteInfo::Type::None, " [name[name ...]]", {} },
                            },
                        },
        },
        ////NOTSUP////  ulimit [-HS] -a
        ////NOTSUP////  ulimit [-HS] [-bcdefiklmnpqrstuvxPRT [limit]]
        ////NOTSUP////  umask [-p] [-S] [mode]
        { ":unalias",   { &ShellContext::builtin_unalias,   { "[-a] [name ...]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "-a" } },
                                { CuiPrompt::CompleteInfo::Type::None, " [name[name ...]]", {} },
                            },
                        },
        },
        { ":unset",     { &ShellContext::builtin_unset,     { "[-fv] [-n] [name ...]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::OptShort, " [opts]", { "-fv|-n" } },
                                { CuiPrompt::CompleteInfo::Type::None, " [name ...]", {} },
                            },
                        },
        },
        ////NOTSUP////  wait [-fn] [-p varname] [id ...]

        // eXtra
        { ":argv",      { &ShellContext::builtin_x_argv,    {}, "", { }, }, },
        { ":rcfile",    { &ShellContext::builtin_x_rcfile,  {}, "", { }, }, },
        { ":info",      { &ShellContext::builtin_x_info,    {}, "", { }, }, },
        { ":options",   { &ShellContext::builtin_x_options, {}, "", { }, }, },
        { ":version",   { &ShellContext::builtin_x_version, {}, "", { }, }, },
        { ":pid",       { &ShellContext::builtin_x_pid,     {}, "", { }, }, },
        { ":ppid",      { &ShellContext::builtin_x_ppid,    {}, "", { }, }, },
        { ":restart",   { &ShellContext::builtin_x_restart, { "[FILE]" },
                            "RED", {
                                { CuiPrompt::CompleteInfo::Type::ScanDir, " [FILE]", {} },
                            },
                        },
        },
        { ":q",         { &ShellContext::builtin_x_quit,    {}, "RED", { }, }, },
        { ":quit",      { &ShellContext::builtin_x_quit,    {}, "RED", { }, }, },
        { ":xtime",     { &ShellContext::builtin_x_time,    {}, "", { }, }, },
        { ":buildtime", { &ShellContext::builtin_x_buildtime,{}, "", { }, }, },
        { ":starttime", { &ShellContext::builtin_x_starttime,{}, "", { }, }, },
        { ":hist",      { &ShellContext::builtin_x_hist,    { "ACTION{save} [name...]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::ParamList, " <action>", { "save" } },
                                { CuiPrompt::CompleteInfo::Type::None, " [name...]", {} },
                            },
                        },
        },
        { ":dict",      { &ShellContext::builtin_x_dict,    { "ACTION{list,del,set,save,init} [name...]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::ParamList, " <action>", { "list","del","set","save","init" } },
                                { CuiPrompt::CompleteInfo::Type::None, " [name...]", {} },
                            },
                        },
        },
        { ":sexpr",     { &ShellContext::builtin_x_sexpr,   { "[0|1]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::ParamList, " [0|1]", { "0","1" } },
                            },
                        },
        },
        { ":debug",     { &ShellContext::builtin_x_debug,   { "[LEVEL]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::ParamList, " [LEVEL]", { "0","1","2","3","4" } },
                            },
                        },
        },
        { ":trace",     { &ShellContext::builtin_x_trace,   { "[LEVEL]" },
                            "", {
                                { CuiPrompt::CompleteInfo::Type::ParamList, " [LEVEL]", { "0","1","2","3","4" } },
                            },
                        },
        },
    };

    int builtin_none(const std::vector<std::string>& args) {
        // No effect, return status is always zero
        return 0;
    }

    int builtin_alias(const std::vector<std::string>& args) {
        if (args.size() < 2) {
            // list alias
            for (const auto& [key, value] : aliases) {
                std::cout << args.at(0) << " " << key << "='" << value << "'" << std::endl;
            }
        } else {
            // register alias
            std::string_view sv = args.at(1);
            std::string_view alias_name, alias_cmd;
            if (size_t pos = sv.find('='); pos != std::string_view::npos) {
                alias_name = sv.substr(0, pos);
                alias_cmd = sv.substr(pos + 1);
            } else {
                alias_name = args.at(1);
                if (args.size() > 2) {
                    alias_cmd = args.at(2);
                }
            }
            alias_cmd = util::trimmed(alias_cmd);
            alias_cmd = util::unquote(alias_cmd);
            aliases[std::string(alias_name)] = alias_cmd;
            XOUT(xout_debug) << args.at(0) << " name=\"" << alias_name << "\""
                << " command=\"" << alias_cmd << "\""
                << std::endl;
        }

        return 0;
    }

    int builtin_bg(const std::vector<std::string>& args) {
        return 0;
    }

    int builtin_cd(const std::vector<std::string>& args) {
        int status = 0;
        std::string path;
        if (args.size() > 1) {
            path = args[1];
        }
        std::string cwd = util::get_cwd();
        if (path == "?") { // show current directory (equivalent to `pwd`)
            std::cerr << "Current directory: " << cwd << std::endl;
        } else if (path == "??") { // show ${PWD}
            char *cstr = ::getenv("PWD");
            std::cerr << "PWD: " << cstr << std::endl;
        } else { // chdir
            bool b = util::change_directory(path, false);
            if (!b) status = -1;
        }
        return status;
    }

    int builtin_command(const std::vector<std::string>& args) {
        int status = 0;
        pid_t pgrp = getpgrp();
        if (args.size() < 2) return status;
        std::vector<std::string> av = std::vector<std::string>(args.begin() + 1, args.end());

        this->jobctrl.job_enter();
        pid_t cpid = -1;
        std::string path = util::find_exec_path(av[0]);
        av[0] = path;
        status = util::spawn_vs(av, cpid, false);
        this->exit_status = status;
        tcsetpgrp(STDIN_FILENO, pgrp);
        this->jobctrl.job_end();
        return status;
    }

    int builtin_exec(const std::vector<std::string>& args) {
        bool opt_c = false; (void)opt_c;
        bool opt_l = false; (void)opt_l;
        bool opt_a = false; (void)opt_a;
        std::string opt_a_name={};
        this->exit_status = 0;
        if (args.size() < 2) return this->exit_status;
        int av_off = 1;
        for (size_t i=1; i<args.size(); i++) {
            auto arg = args[i];
            if (arg == "-c") {
                opt_c = true;
                av_off++;
            } else if (arg == "-l") {
                opt_l = true;
                av_off++;
            } else if (arg == "-a") {
                if ((i+1) >= args.size()) {
                    std::cerr << "Need more argument" << std::endl;
                    this->exit_status = 127;
                    return this->exit_status;
                }
                opt_a_name = args[i+1];
                opt_a = true;
                i++;
                av_off+=2;
                break;
            } else if (arg.compare(0, strlen("-a="), "-a=") == 0) {
                opt_a_name = arg.substr(strlen("-a="));
                opt_a = true;
                av_off++;
                break;
            } else {
                break;
            }
        }

        std::vector<std::string> av = std::vector<std::string>(args.begin() + av_off, args.end());
        std::string pathname = util::find_exec_path(av[0]);
        if (opt_a) {
            av[0] = opt_a_name;
        }
        this->exit_status = 0;
        this->exit_status = util::exec_vs(av, pathname);
        return this->exit_status; // This part is not executed if succeeded
    }

    int builtin_exit(const std::vector<std::string>& args) {
        bool opt_f = false; (void)opt_f;
        this->exit_status = 0;
        for (size_t i=1; i<args.size(); i++) {
            auto arg = args[i];
            if (arg == "-f") {
                opt_f = true;
            } else {
                this->exit_status = std::stoi(arg);
            }
        }
        if (opt_f) {
            ::exit(this->exit_status);
        } else {
            REPL = 0;
        }
        return this->exit_status;
    }

    int builtin_export(const std::vector<std::string>& args) {
        int status = 0;
        std::string cmd, var, value;
        bool opt_f = false; (void)opt_f;
        bool opt_n = false; (void)opt_n;
        bool opt_d = false; (void)opt_d;
        bool opt_p = false; (void)opt_p;
        if (args.size() > 0) cmd = args[0];
        for (size_t i=1; i<args.size(); i++) {
            auto name = args[i];
            if (name == "-f") {
                opt_f = true;
            } else if (name == "-n") {
                opt_n = true;
            } else if (name == "-d") {
                opt_d = true;
            } else if (name == "-p") {
                opt_p = true;
            } else if (var.empty()) {
                var = name;
            } else {
                value += name;
            }
        }
        if (value[0] == '=') {
            value = value.substr(+1);
        }
        XOUT(xout_debug)
            << "cmd=\"" << cmd << "\""
            << " opt=\"" << "f:" << opt_f << " n:" << opt_n
                    << " d:" << opt_d << " p:" << opt_p << "\""
            << " var=\"" << var << "\""
            << " value=\"" << value << "\""
            << std::endl;
        if (opt_p) {
            for (char **env = environ; *env != NULL; env++) {
                std::cout << *env << std::endl;
            }
        } else if (opt_d) {
            if (!var.empty()) {
                status = ::unsetenv(var.c_str());
            }
        } else if (opt_n) {
            if (!var.empty()) {
                char* cstr = ::getenv(var.c_str());

                // set to local variable
                variables[var] = std::string(cstr);

                // remove environment variable
                status = ::unsetenv(var.c_str());
            }
        } else if (opt_f) {
            // TODO: set as function
        } else {
            if (!var.empty()) {
                std::string_view sv = var;
                if (size_t pos = sv.find('='); pos != std::string_view::npos) {
                    std::string_view k = sv.substr(0, pos);
                    std::string_view v = sv.substr(pos + 1);
                    v = util::trimmed(v);
                    v = util::trimmed(v, "'\"");
                    value = std::string(v);
                    var = std::string(k);
                } else if (value.empty()) {
                    value = ::stringify(getVariable(var, true));
                }
                XOUT(xout_debug) << var << "=\"" << value << "\"" << std::endl;
                status = ::setenv(var.c_str(), value.c_str(), 1);
            }
        }
        return status;
    }

    int builtin_help(const std::vector<std::string>& args) {
        for (const auto& [key, value] : builtin_commands) {
            std::stringstream ss;
            size_t count = 0;
            for (const auto& s : value.usage) {
                if (count > 0) ss << std::endl;
                ss << key << "\t" << s;
                count++;
            }
            if (!ss.str().empty()) {
                std::cout << ss.str() << std::endl;
            } else {
                std::cout << key << std::endl;
            }
        }
        return 0;
    }

    int exec_source(const std::string &code, const std::vector<std::string>& args);

    //  .  filename [arguments]
    //  source filename [arguments]
    int builtin_source(const std::vector<std::string>& args) {
        if (args.size() < 2) return 0;
        std::string filename = args[1];
        std::vector<std::string> source_av(args.begin()+2, args.end());

        if (filename.find('/') == std::string::npos) { // !contains('/')
            std::error_code ec;
            std::filesystem::path p = util::resolve_user_path(filename, ec);
            filename = p.string();
        }

        std::ifstream ifs(filename, std::ios::binary);
        if (!ifs) {
            std::cerr << "Error: open file \"" << filename << "\"" << std::endl
                << std::flush;
            return -1;
        }

        std::string line;
        std::string code;
#if 0
        std::stringstream ss;
        while (std::getline(ifs, line)) {
            std::cout << line << std::endl;
            ss << util::trimmed(line) << std::endl;
        }
        ss.flush();
        code = ss.str();
#else
        bool b = ::get_file(ifs, code);
        if (!b) {
            std::cerr << "Error: read file \"" << filename << "\"" << std::endl
                << std::flush;
            ifs.close();
            return -1;
        }
#endif

        return exec_source(code, source_av);
    }

    // Function to determine if the string passed as an argument is a keyword
    static bool cmd_is_keyword(const std::string& name) {
        // Create a temporary ANTLR stream to parse the input string (e.g., "if")
        antlr4::ANTLRInputStream input(name);
        a4shLexer lexer(&input);
        antlr4::CommonTokenStream tokens(&lexer);
        a4shParser parser(&tokens);

        // Clear error listeners to prevent syntax errors from being printed to the screen (optional)
        parser.removeErrorListeners();

        // Parse the target word and obtain the parse tree (Context)
        // Simply call the rule function to check if the entire input matches "keyword"
        auto* ctx = parser.keyword();

        // Check if parsing succeeded and the entire input string was fully consumed
        // tokens.LA(1) == antlr4::Token::EOF ensures there are no trailing characters
        if (ctx != nullptr && !ctx->exception && tokens.LA(1) == antlr4::Token::EOF) {
            // It perfectly matches the "keyword" rule defined in the .g4 file
            XOUT(xout_debug) << name << " is a shell keyword" << std::endl;
            return true;
        } else {
            XOUT(xout_debug) << name << " is not a shell keyword" << std::endl;
            return false;
        }
    }

    int builtin_set(const std::vector<std::string>& args) {
        for (const auto& [key, val] : variables) {
            std::string type_name = ::get_type_name(val);
            std::string val_str = ::stringify(val);
#if 0
            if (auto p = std::get_if<std::monostate>(&val)) {
                XOUT(xout_debug) << "key=" << key << " type_name=" << type_name << " val_str=" << val_str << " p=" << p << std::endl;
            } else if (auto p = std::get_if<int>(&val)) {
                XOUT(xout_debug) << "key=" << key << " type_name=" << type_name << " val_str=" << val_str << " p=" << p << std::endl;
            } else if (auto p = std::get_if<std::string>(&val)) {
                XOUT(xout_debug) << "key=" << key << " type_name=" << type_name << " val_str=" << val_str << " p=" << p << std::endl;
            } else if (auto p = std::get_if<std::vector<int>>(&val)) {
                XOUT(xout_debug) << "key=" << key << " type_name=" << type_name << " val_str=" << val_str << " p=" << p << std::endl;
            } else if (auto p = std::get_if<std::vector<std::string>>(&val)) {
                XOUT(xout_debug) << "key=" << key << " type_name=" << type_name << " val_str=" << val_str << " p=" << p << std::endl;
            } else if (auto p = std::get_if<struct alias>(&val)) {
                XOUT(xout_debug) << "key=" << key << " type_name=" << type_name << " val_str=" << val_str << " p=" << p << std::endl;
            } else if (auto p = std::get_if<struct function>(&val)) {
                XOUT(xout_debug) << "key=" << key << " type_name=" << type_name << " val_str=" << val_str << " p=" << p << std::endl;
            }
#endif
            if ((type_name == "string") &&
                std::any_of(val_str.begin(), val_str.end(), [](unsigned char c)
                    { return std::isspace(c); })
               ) {
                val_str = "'" + val_str + "'";
            }
            std::cout << key << "=" << val_str << "\t# " << type_name << std::endl;
        }
        return 0;
    }

    int builtin_type(const std::vector<std::string>& args) {
        // decide builtin or external
        int status = 0;

        // options [-aftpP] will be parsed, but not supported
        bool opt_a = false; (void)opt_a;
        bool opt_f = false; (void)opt_f;
        bool opt_t = false; (void)opt_t;
        bool opt_p = false; (void)opt_p;
        bool opt_P = false; (void)opt_P;

        for (size_t i=1; i<args.size(); i++) {
            auto name = args[i];
            if (name == "-a") {
                opt_a = true;
            } else if (name == "-f") {
                opt_f = true;
            } else if (name == "-t") {
                opt_t = true;
            } else if (name == "-p") {
                opt_p = true;
            } else if (name == "-P") {
                opt_P = true;
            } else {
                std::string cmd;
                CommandType ct = cmd_type(name, &cmd);
                if (ct == CommandType::Keyword) {
                    if (opt_t) {
                        std::cout << "keyword" << std::endl;
                    } else {
                        std::cout << name << " is a shell keyword" << std::endl;
                    }
                } else if (ct == CommandType::Alias) {
                    if (opt_t) {
                        std::cout << "alias" << std::endl;
                    } else {
                        std::cout << name << " is a alias to `" << aliases[name] << "'" << std::endl;
                    }
                } else if (ct == CommandType::Builtin) {
                    if (opt_t) {
                        std::cout << "builtin" << std::endl;
                    } else {
                        std::cout << name << " is a shell builtin" << std::endl;
                    }
                } else if (ct == CommandType::File) {
                    if (opt_t) {
                        std::cout << "file" << std::endl;
                    } else {
                        std::cout << name << " is " << cmd << std::endl;
                    }
                } else {
                    if (!opt_t) {
                        std::cout << "type: " << name << ": not found" << std::endl;
                    }
                    status = 1;
                }
            }
        }
        return status;
    }

    int builtin_unalias(const std::vector<std::string>& args) {
        bool opt_a = false; (void)opt_a;
        for (size_t i=1; i<args.size(); i++) {
            auto name = args[i];
            if (name == "-a") {
                opt_a = true;
            }
        }
        if (opt_a) { // clear all aliases
            XOUT(xout_debug) << "cmd=\"" << args[0] << "\"" << " opt=\"" << "a:" << opt_a << "\"" << std::endl;
            aliases.clear();
        } else { // erase by name
            for (size_t i=1; i<args.size(); i++) {
                auto name = args[i];
                if (name[0] != '-') {
                    XOUT(xout_debug) << "cmd=\"" << args[0] << "\"" << " name=\"" << name << "\"" << std::endl;
                    aliases.erase(name);
                }
            }
        }
        return 0;
    }

    int builtin_unset(const std::vector<std::string>& args) {
        bool opt_f = false; (void)opt_f;
        bool opt_v = false; (void)opt_v;
        bool opt_n = false; (void)opt_n;
        for (size_t i=1; i<args.size(); i++) {
            auto name = args[i];
            if (name == "-f") {
                opt_f = true;
            } else if (name == "-v") {
                opt_v = true;
            } else if (name == "-n") {
                opt_n = true;
            }
        }
        XOUT(xout_debug)
            << "cmd=\"" << args[0] << "\""
            << " opt=\"" << "f:" << opt_f << " v:" << opt_v << " n:" << opt_n
            << std::endl;
        for (size_t i=1; i<args.size(); i++) {
            auto name = args[i];
            if (name[0] != '-') {
                XOUT(xout_debug) << "cmd=\"" << args[0] << "\"" << " name=\"" << name << "\"" << std::endl;
                variables.erase(name);
            }
        }
        return 0;
    }

    // eXtra
    int builtin_x_argv(const std::vector<std::string>& args) {
        std::cout << "program_path=\"" << program_path << "\"" << std::endl;
        std::cout << "argc=" << program_argc << std::endl;
        for (int i=0; i<program_argc; i++) {
            std::cout << "argv[" << i << "]=\"" << program_argv[i] << "\"" << std::endl;
        }
        return 0;
    }
    int builtin_x_rcfile(const std::vector<std::string>& args) {
        std::cout << this->rc_files_loaded.size() << " file"
            << ((this->rc_files_loaded.size() > 1) ? "s" : "") << " loaded" << std::endl;
        for (size_t i=0; i<this->rc_files_loaded.size(); i++) {
            std::cout << "[" << i << "] " << this->rc_files_loaded[i] << "" << std::endl;
        }
        return 0;
    }
    int builtin_x_info(const std::vector<std::string>& args) {
        std::cout << "BINARY          \"" << program_path << "\"" << std::endl;
        std::cout << "PROJECT         " << PROJECT_NAME << std::endl;
        std::cout << "VERSION         " << VERSION_STRING << std::endl;
        std::cout << "  MAJOR         " << VERSION_MAJOR << std::endl;
        std::cout << "  MINOR         " << VERSION_MINOR << std::endl;
        std::cout << "  PATCH         " << VERSION_PATCH << std::endl;
        std::cout << "  TWEAK         " << VERSION_TWEAK << std::endl;
        std::cout << "DESCRIPTION     " << PROJECT_DESCRIPTION << std::endl;
        if (PROJECT_HOMEPAGE_URL[0]) {
            std::cout << "HOMEPAGE URL    " << PROJECT_HOMEPAGE_URL << std::endl;
        }
        if (PROJECT_SPDX_LICENSE[0]) {
            std::cout << "SPDX LICENSE    " << PROJECT_SPDX_LICENSE << std::endl;
        }
#if defined(GIT_COMMIT_HASH)
        std::cout << "GIT COMMIT      " << GIT_COMMIT_HASH;
        #if defined(GIT_COMMIT_HASH_SHORT)
        std::cout << " [" << GIT_COMMIT_HASH_SHORT << "]";
        #endif // GIT_COMMIT_HASH_SHORT
        std::cout << std::endl;
        #if defined(GIT_COMMIT_DATE)
        std::cout << "  DATE          " << GIT_COMMIT_DATE << std::endl;
        #endif // GIT_COMMIT_DATE
        #if defined(GIT_COMMIT_AUTHOR)
        std::cout << "  AUTHOR        " << GIT_COMMIT_AUTHOR;
        #if defined(GIT_COMMIT_EMAIL)
        std::cout << " <" << GIT_COMMIT_EMAIL << ">";
        #endif // GIT_COMMIT_EMAIL
        std::cout << std::endl;
        #endif // GIT_COMMIT_AUTHOR
        #if defined(GIT_BRANCH_NAME)
        std::cout << "  BRANCH        " << GIT_BRANCH_NAME << std::endl;
        #endif // GIT_BRANCH_NAME
#endif // GIT_COMMIT_HASH
        std::cout << "BUILD TYPE      " << BUILD_TYPE << std::endl;
        std::cout << "TARGET TRIPLET  " << TARGET_TRIPLET << std::endl;

        if (this->cuiPrompt) {
        std::cout << "REPL            " << cuiPrompt->lib_name << std::endl;
        std::cout << "  DICTIONARY    \"" << cuiPrompt->dictionary_file << "\"" << std::endl;
        std::cout << "  HISTORY       \"" << cuiPrompt->history_file << "\"" << std::endl;
        // cuiPrompt->usage();
        }
        if (this->rc_files_loaded.size() > 0) {
        std::cout << "RC FILES        " << this->rc_files_loaded.size() << std::endl;
        for (size_t i=0; i<this->rc_files_loaded.size(); i++) {
        std::cout << "                \"" << this->rc_files_loaded[i] << "\"" << std::endl;
        }
        }
        return 0;
    }
    template <typename T>
    std::ostream& print_value(std::ostream& os, const T& val) {
        if constexpr (std::is_pointer_v<T>) {
            if (val == nullptr) {
                return os << "(null)";
            }
        }
        return os << val; // const char* なら文字列、それ以外のポインタならアドレス
    }
    int builtin_x_options(const std::vector<std::string>& args) {
        std::cout << std::boolalpha; // boolを true/false で表示
#define X(type, name, default_val) \
        print_value(std::cout << #name << " = ", g_opts.name) << std::endl;
        OPTIONS_LIST
#undef X
            return 0;
    }
    int builtin_x_version(const std::vector<std::string>& args) {
        std::cout << PROJECT_NAME << " version " << VERSION_STRING << std::endl;
        return 0;
    }
    int builtin_x_pid(const std::vector<std::string>& args) {
        pid_t pid = ::getpid();
        std::cout << "pid: " << pid << std::endl;
        return 0;
    }
    int builtin_x_ppid(const std::vector<std::string>& args) {
        pid_t ppid = ::getppid();
        std::cout << "ppid: " << ppid << std::endl;
        return 0;
    }
    int builtin_x_restart(const std::vector<std::string>& args) {
        if (args.size() > 1) {
            program_path = args[1];
            program_argv[0] = program_path.c_str();
        }
        XOUT(xout_debug) << __func__ << ":"
            << "program_path=\"" << program_path << "\""
            << std::endl;
        return util::restart_self(program_path, program_argc, program_argv);
    }
    int builtin_x_quit(const std::vector<std::string>& args) {
        XOUT(xout_debug) << __func__ << ":"
            << "program_path=\"" << program_path << "\""
            << std::endl;
        std::cout << "bye!!" << std::endl;
        REPL = 0;
        return 0;
    }
    int builtin_x_time(const std::vector<std::string>& args) {
        if (args.size() < 2) {
            std::string s = util::elapsed_time_string(program_steady_time);
            std::cout << "elapsed: " << s << std::endl;
        }  else for (size_t i=1; i<args.size(); i++) {
            auto arg = args[i];
            if ((arg == "-h") || (arg == "--help")) {
                std::cout << "Usage: :time [OPTIONS]" << std::endl
                    << "print system resource usage." << std::endl
                    << std::endl
                    << "  -b, --build              print build time" << std::endl
                    << "  -s, --start              print start time" << std::endl
                    << "  -e, --elapsed            print elapsed time" << std::endl
                    ;
            } else if ((arg == "-b") || (arg == "--build")) {
                return builtin_x_buildtime(args);
            } else if ((arg == "-s") || (arg == "--start")) {
                return builtin_x_starttime(args);
            } else if ((arg == "-e") || (arg == "--elapsed")) {
                std::string s = util::elapsed_time_string(program_steady_time);
                std::cout << "elapsed: " << s << std::endl;
            }
        }
        return 0;
    }
    int builtin_x_buildtime(const std::vector<std::string>& args) {
#if defined(BUILD_TIMESTAMP)
        const char* timestamp = BUILD_TIMESTAMP;
#else
        const char* timestamp = __DATE__ " " __TIME__;
#endif
        std::cout << "build: " << timestamp << std::endl;
        return 0;
    }
    int builtin_x_starttime(const std::vector<std::string>& args) {
        std::time_t time_t_time = std::chrono::system_clock::to_time_t(program_start_time);
        std::tm local_time;
        #if defined(_MSC_VER) // Windows (Visual Studio)
            ::localtime_s(&local_time, &time_t_time);
        #else // Linux / macOS
            ::localtime_r(&time_t_time, &local_time);
        #endif
        std::cout << "start: " << std::put_time(&local_time, "%Y-%m-%d %H:%M:%S") << std::endl;
        return 0;
    }
    int builtin_x_hist(const std::vector<std::string>& args) {
        XOUT(xout_debug) << __func__ << ":" << std::endl;
        std::string action;
        if (args.size() > 1) {
            action = args[1];
            std::cout << "action:" << args[1] << std::endl;
        }
        std::string params;
        for (size_t i=2; i<args.size(); i++) {
            params += " " + args[i];
        }
        if (action.empty()) {
            std::cout << "history: \"" << cuiPrompt->history_file << "\"" << std::endl;
        } else if (action == "save") {
            std::cout << "saving to \"" << cuiPrompt->history_file << "\"" << std::endl;
            cuiPrompt->history_save();
        }
        return 0;
    }
    int builtin_x_dict(const std::vector<std::string>& args) {
        // ACTION{list,del,set,save,init} [name...]
        XOUT(xout_debug) << __func__ << ":" << std::endl;
        std::vector<std::string> dict_args;
        std::string action;
        if (args.size() > 1) {
            action = args[1];
            // std::cout << "action:" << args[1] << std::endl;
            dict_args = std::vector<std::string>(args.begin() + 1, args.end());
        }
        std::string params;
        for (size_t i=2; i<args.size(); i++) {
            params += " " + args[i];
        }
        if (!this->cuiPrompt) {
            std::cout << "Error: currently not using CUI prompt." << std::endl;
        } else if (action.empty()) {
            std::cout << "dictionary: \"" << cuiPrompt->dictionary_file << "\"" << std::endl;
        } else if (action == "save") {
            std::cout << "saving to ";
            cuiPrompt->dictionary_save();
        } else if ((action == "list") || (action == "del") || (action == "set")) {
            bool status = cuiPrompt->dictionary_manage(dict_args);
#if 0
            if (!status) cuiPrompt->dictionary_add(cmd);
#else
            (void)status;
#endif
        } else if (action == "init") {
            cuiPrompt->command_dictionary.dict.clear();
            long long now = CuiPrompt::get_current_timestamp();
            for (const auto& [k, v] : builtin_commands) {
                std::string color_name = v.color_name.empty() ? "YELLOW" : v.color_name;
                cuiPrompt->command_dictionary.dict.push_back({k
                        , { now, 5, CuiPrompt::DataOrigin::System, color_name}
                        , v.vinfo
                        });
            }
        }
        return 0;
    }
    int builtin_x_sexpr(const std::vector<std::string>& args) {
        XOUT(xout_debug) << __func__ << ":" << std::endl;
        if (args.size() > 1) {
            std::cout << "args[1]=" << args[1] << std::endl;
            int n = std::stoi(args[1]);
            g_opts.x_sexpr = n;
        }
        std::cout << "g_opts.x-sexpr: " << g_opts.x_sexpr << std::endl;
        return 0;
    }
    int builtin_x_debug(const std::vector<std::string>& args) {
        XOUT(xout_debug) << __func__ << ":" << std::endl;
        if (args.size() > 1) {
            std::cout << "args[1]=" << args[1] << std::endl;
            int n = std::stoi(args[1]);
            g_opts.x_debug = n;
        }
        std::cout << "g_opts.x-debug: " << g_opts.x_debug << std::endl;
        return 0;
    }
    int builtin_x_trace(const std::vector<std::string>& args) {
        XOUT(xout_debug) << __func__ << ":" << std::endl;
        if (args.size() > 1) {
            int n = std::stoi(args[1]);
            g_opts.x_trace = n;
        }
        std::cout << "g_opts.x-trace: " << g_opts.x_trace << std::endl;
        return 0;
    }

};

}; // namespace a4sh

#endif // SHELLCONTEXT_HPP
