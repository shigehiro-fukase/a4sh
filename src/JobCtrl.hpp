#pragma once
#ifndef JOBCTRL_HPP
#define JOBCTRL_HPP

#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <termios.h>

#include "InputOutput.hpp"
extern int signal_register(void);

namespace a4sh {

struct job_t {
    pid_t pid;
    int status;
    std::vector<std::string> args;
    bool bg;
};
class JobCtrl {
    pid_t pgid;
public:
    std::vector<job_t> jobs;

    JobCtrl() {
        pgid = getpgrp();
    }
    ~JobCtrl() {
    }
    void job_enter() {
        XOUT(xout_trace) << "enter" << std::endl;
        // Ignore signals
        signal(SIGINT, SIG_IGN);   // Ctrl-C
        signal(SIGTSTP, SIG_IGN);  // Ctrl-Z
        signal(SIGTTOU, SIG_IGN);  // Ignore background signals when changing terminal control
    }
    void job_end() {
        XOUT(xout_trace) << "enter" << std::endl;
        signal(SIGINT, SIG_DFL);
        signal(SIGTSTP, SIG_DFL);
        // signal(SIGTTOU, SIG_DFL);
        ::signal_register();
    }
    void job_exit() {
        XOUT(xout_trace) << "enter" << std::endl;
        // restore terminal control
        tcsetpgrp(STDIN_FILENO, pgid);
    }

    int job(const std::vector<std::string>& args, bool bg) {
        int status;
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

            status = util::exec_vs(args);
        } else {
            // parent process
            struct job_t job;
            job.args = args; // copy
            job.bg = bg;
            job.pid = pid;
            job.status = 0;
            jobs.push_back(job);

            setpgid(pid, pid);
            tcsetpgrp(STDIN_FILENO, pid);

            if (!bg) {
                wait(&status);
                job.status = status;
            }

            tcsetpgrp(STDIN_FILENO, pgid);
        }
        return status;
    }

};

}; // namespace a4sh

#endif // JOBCTRL_HPP
