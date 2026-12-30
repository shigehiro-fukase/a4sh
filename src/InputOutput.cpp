#include <cstdlib>
#include <streambuf>
#include <istream>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include <signal.h>
#include <unistd.h>
#include <poll.h>
#include <errno.h>

#include "Options.hpp"
#include "InputOutput.hpp"

static nullbuf null_buffer;
std::ostream cnull(&null_buffer);

static OptStreamBuf x_trace_buffer(std::cout, &g_opts.x_trace, "x-trace> ");
static OptStreamBuf x_debug_buffer(std::cout, &g_opts.x_debug, "x-debug> ");
OptOstream xout_trace(x_trace_buffer);
OptOstream xout_debug(x_debug_buffer);

extern volatile sig_atomic_t g_signal_received;

static int wait_stdin_pollin(void) {
    struct pollfd pfd;
    pfd.fd = STDIN_FILENO;
    pfd.events = POLLIN;
    int ret = -1;
    while (true) {
        // poll wait input or signal, TIMEOUT:-1 (infinite)
        // changed timeout: -1 -> 100ms
        ret = poll(&pfd, 1, 100);

        if (ret < 0) {
            if (errno == EINTR && g_signal_received) {
                // Ctrl-C interrupt
                // g_signal_received = 0;
                // to be continued to next input
                break;
            }
            perror("poll error");
            // ::exit(1);
            return 1;
        }

        if (pfd.revents & POLLIN) {
            ret = 0;
            break; // success
        }
    }
    return ret;
}
int get_line(std::istream &is, std::string &s) {
    int ret = 0;
    if (&is == &std::cin) {
        ret = wait_stdin_pollin();
    }

    if (ret == 0) {
        if ((&is == &std::cin)
            && (is.rdbuf()->in_avail() > 0)
            && (is.peek() == '\n')
           ) {
            is.ignore();
        }

        if (!std::getline(is, s)) {
            // Ctrl-D (EOF), stream closed
            return -1;
        }
    }
    return ret;
}
int get_line(FILE *fp, std::string &s) {
    char *lineptr = nullptr;
    size_t n = 0;

    int ret = 0;
    if (fp == stdin) {
        ret = wait_stdin_pollin();
    }

    if (ret == 0) {
        ssize_t nread = ::getline(&lineptr, &n, fp);
        if (nread != -1) {
            s = lineptr;
        } else {
            s.clear(); // EOF
        }
        if (lineptr) {
            ::free(lineptr);
        }
    }
    return ret;
}

bool get_file(std::istream &is, std::string &s) {
    std::stringstream ss;
    if (is.rdbuf()->in_avail() > 0) {
        ss << is.rdbuf();
        s = ss.str();
        return true;
    }
    return false;
}
bool get_file(FILE *fp, std::string &s) {
    long pos;
    size_t binsize;
    char *bindata;

    if (fseek(fp, 0, SEEK_END) != 0) {
        return -1;
    }
    pos = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    binsize = (size_t) pos;
    bindata = (char*) malloc(binsize);
    if (!bindata) {
        return false; // -ENOMEM
    }
    if (fread(bindata, 1, (size_t)binsize, fp)) {
        XOUT(xout_debug) << binsize << " bytes loaded." << std::endl;
    } else {
        if (bindata) free(bindata);
        return false; // -EIO
    }
    s = bindata;
    if (bindata) free(bindata);
    return true;
}

