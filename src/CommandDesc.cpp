#include "CommandDesc.hpp"
#include "ShellContext.hpp"

#include "a4sh/config.h"

namespace a4sh {

int CommandDesc::setName(const std::string &name) {
    std::string path;
    this->command_name = name;
    this->command_type = shctx.cmd_type(this->command_name, &this->command_path);
    if (this->command_type == CommandType::Alias) {
        const std::string &alias_cmd = shctx.aliases[this->command_name];
        XOUT(xout_debug) << "alias_cmd=" << alias_cmd << std::endl;
        std::vector<std::string_view> vsv = util::split_string_view(alias_cmd, " \t\f");
        for (size_t i=0; i<vsv.size(); i++) {
            const std::string &sv = std::string(vsv[i]);
            XOUT(xout_debug) << "[" << i << "]=" << sv << std::endl;
            if (i==0) {
                std::string path1;
                if (shctx.cmd_is_builtin(sv)) {
                    XOUT(xout_debug) << "builtin" << std::endl;
                    this->builtin_func_ptr = ShellContext::at(shctx.builtin_commands, sv).fn;
                    this->builtin_command = true;
                    this->argv.push_back(sv);
                } else if (shctx.cmd_is_file(sv, &path1)) {
                    XOUT(xout_debug) << "file" << std::endl;
                    XOUT(xout_debug) << "cmd path=" << path1 << std::endl;
                    this->argv.push_back(path1);
                } else {
                    XOUT(xout_debug) << "none" << std::endl;
                    std::cerr << PROJECT_NAME << ":"
                        << " alias " << name << ":"
                        << " command " << alias_cmd << ":"
                        << " No such file or directory"
                        << std::endl;
                    return 127;
                }
            } else {
                this->argv.push_back(sv);
            }
        }
    } else if (this->command_type == CommandType::Builtin) {
        XOUT(xout_debug) << "cmd_name=" << this->command_name << " is a builtin command" << std::endl;
        this->builtin_func_ptr = ShellContext::at(shctx.builtin_commands, this->command_name).fn;
        this->builtin_command = true;
        this->argv.push_back(this->command_name);
    } else if (this->command_type == CommandType::File) {
        XOUT(xout_debug) << "cmd path=" << this->command_path << std::endl;
        this->argv.push_back(this->command_path);
    } else {
        XOUT(xout_debug) << "unknown path=" << this->command_path << std::endl;
        std::cerr << PROJECT_NAME << ": " << name << ": No such file or directory" << std::endl;
        return 127;
    }

    return 0;
}

int CommandDesc::execute(bool bg) {
    int status = 1;
    pid_t pgrp = getpgrp();
    if (this->builtin_command && this->builtin_func_ptr) {
        if (!bg) {
            // job にせず、直接実行する
            // TODO: create scope
            status = (shctx.*this->builtin_func_ptr)(this->argv);
            // TODO: destroy scope
            return status;
        } else {
            // TODO: fork process and execute function
            return status;
        }
    } else {
        shctx.jobctrl.job_enter();
        pid_t cpid = -1;
        status = util::spawn_vs(this->argv, cpid, !bg);
        if (!bg) {
            if (WIFSIGNALED(status) || WIFSTOPPED(status)) {
                std::cout << std::endl
                    << "[Child process (" << cpid << ")" << " " << (
                            (WIFSIGNALED(status)) ? "terminated" :
                            (WIFSTOPPED(status)) ? "stopped" :
                            "done")
                    << " by signal " << WTERMSIG(status)
                    << " (e.g., Ctrl-" << " " << (
                                (WIFSIGNALED(status)) ? "C" :
                                (WIFSTOPPED(status)) ? "Z" :
                                "?")
                    << ")]"
                    << std::endl;
            }
            XOUT(xout_debug) << "status=" << WEXITSTATUS(status) << std::endl;
            if (WIFSIGNALED(status)) {
            } else if (WIFSTOPPED(status)) {
                // If necessary, add the stopped PID to the job list (background) here
            }

            // TODO: set status to value $?
            shctx.exit_status = status;

            tcsetpgrp(STDIN_FILENO, pgrp);
            shctx.jobctrl.job_end();
        } else {
            // TODO: set status to someware?
            shctx.last_status = status;
        }
        return status;
    }
}

}; // namespace a4sh

