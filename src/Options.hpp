#pragma once
#ifndef OPTIONS_HPP
#define OPTIONS_HPP

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

#include "a4sh/config.h"

#define OPTIONS_LIST \
    X(const char *,     input,          nullptr) \
    X(std::istream *,   isp,            nullptr) \
    X(FILE *,           ifp,            nullptr) \
    X(int,              input_string,   0) \
    X(int,              interactive,    0) \
    X(int,              login,          0) \
    X(int,              restricted,     0) \
    X(int,              noprofile,      0) \
    X(int,              norc,           0) \
    X(std::string,      rcfile,         "") \
    X(int,              x_sexpr,        0) \
    X(int,              x_repl,         3) \
    X(int,              x_select_repl,  0) \
    X(int,              x_trace,        0) \
    X(int,              x_debug,        0) \
    X(std::string,      x_repl_hist,    "") \
    X(std::string,      x_repl_dict,    "") \
    /**/

struct options {
#define X(type, name, default_val) type name = default_val;
    OPTIONS_LIST
#undef X
};

static inline int parse_options(struct options &opt, int argc, const char **argv) {
    bool accept_options = true;
    int i;
    for (i=1; i<argc; ++i) {
        const char *arg = argv[i];
        if (accept_options) {
            if (strcmp(arg, "-c")==0) {
                if ((i+1) >= argc) { perror("Need an integer argument"); return -1; }
                const char *av1 = argv[i+1];
                if (!av1) { perror("Need an string argument"); return -1; }
                opt.input = av1;
                opt.input_string = 1;
                i++;
            } else if (strcmp(arg, "-i")==0) { // (bash compat) interractive
                opt.interactive = 1;
                opt.isp = &std::cin;
                opt.ifp = stdin;
            } else if ((strcmp(arg, "-l")==0) || (strcmp(arg, "--login")==0)) { // (bash compat) as login shell (NOTSUP)
                opt.login = 1;
                opt.isp = &std::cin;
                opt.ifp = stdin;
            } else if ((strcmp(arg, "-r")==0) || (strcmp(arg, "--restricted")==0)) { // (bash compat) restricted (NOTSUP)
                opt.restricted = 1;
            } else if (strcmp(arg, "-s")==0) { // (bash compat) read command from stdin
                opt.isp = &std::cin;
                opt.ifp = stdin;
            } else if (strcmp(arg, "--noprofile")==0) { // no profile
                opt.noprofile = 1;
            } else if (strcmp(arg, "--norc")==0) { // no rc file
                opt.norc = 1;
            } else if (strcmp(arg, "--rcfile")==0) { // specify rc file
                if ((i+1) >= argc) { perror("Need more argument"); return -1; }
                const char *av1 = argv[i+1];
                if (!av1) { perror("Need an string argument"); return -1; }
                opt.rcfile = av1;
                i++;
            } else if (strncmp(arg, "--rcfile=", strlen("--rcfile="))==0) {
                const char *p = arg;
                while ((*p) != '=') p++;
                opt.rcfile = ++p;
            } else if (strcmp(arg, "--version")==0) {
                std::cout << PROJECT_NAME << " version " << VERSION_STRING << std::endl;
                exit(0);
            } else if (strcmp(arg, "--x-sexpr")==0) { // show S-expression
                if ((i+1) >= argc) { perror("Need an integer argument"); return -1; }
                const char *av1 = argv[i+1];
                if (!av1) { perror("Need an string argument"); return -1; }
                opt.x_sexpr = ::atoi(av1);
                i++;
            } else if (strncmp(arg, "--x-sexpr=", strlen("--x-sexpr="))==0) {
                const char *p = arg;
                while ((*p) != '=') p++;
                opt.x_sexpr = ::atoi(++p);
            } else if (strcmp(arg, "--x-repl")==0) {
                if ((i+1) >= argc) { perror("Need an integer argument"); return -1; }
                const char *av1 = argv[i+1];
                if (!av1) { perror("Need an string argument"); return -1; }
                opt.x_repl = ::atoi(av1);
                i++;
            } else if (strncmp(arg, "--x-repl=", strlen("--x-repl="))==0) {
                const char *p = arg;
                while ((*p) != '=') p++;
                opt.x_repl = ::atoi(++p);
            } else if (strcmp(arg, "--x-select-repl")==0) { // select REPL engine
                opt.x_select_repl = 1;
            } else if (strcmp(arg, "--x-repl-hist")==0) {
                if ((i+1) >= argc) { perror("Need an argument filename"); return -1; }
                opt.x_repl_hist = std::string(argv[i+1]);
                i++;
            } else if (strncmp(arg, "--x-repl-hist=", strlen("--x-repl-hist="))==0) {
                const char *p = arg;
                while ((*p) != '=') p++;
                opt.x_repl_hist = std::string(++p);
            } else if (strcmp(arg, "--x-repl-dict")==0) {
                if ((i+1) >= argc) { perror("Need an argument filename"); return -1; }
                opt.x_repl_dict = std::string(argv[i+1]);
                i++;
            } else if (strncmp(arg, "--x-repl-dict=", strlen("--x-repl-dict="))==0) {
                const char *p = arg;
                while ((*p) != '=') p++;
                opt.x_repl_dict = std::string(++p);
            } else if (strcmp(arg, "--x-trace")==0) {
                opt.x_trace = 1;
            } else if (strncmp(arg, "--x-trace=", strlen("--x-trace="))==0) {
                const char *p = arg;
                while ((*p) != '=') p++;
                opt.x_trace = ::atoi(++p);
            } else if (strcmp(arg, "--x-debug")==0) {
                opt.x_debug = 1;
            } else if (strncmp(arg, "--x-debug=", strlen("--x-debug="))==0) {
                const char *p = arg;
                while ((*p) != '=') p++;
                opt.x_debug = ::atoi(++p);
            } else if (strcmp(arg, "--")==0) {
                accept_options = false;
            } else if (*arg == '-') { // skip unknown options
            } else {
                accept_options = false;
                i--;
            }
        } else if (arg && *arg) {
            if (strcmp(arg, "-")==0) {
                opt.isp = &std::cin;
                opt.ifp = stdin;
            } else if (!opt.input_string) {
                opt.input = arg;
                static std::ifstream ifs(opt.input, std::ios::binary);
                if (!ifs) {
                    std::cerr << "Can't open file \"" << opt.input << "\"" << std::endl
                        << std::flush;
                    return -1;
                }
                opt.isp = &ifs;
            }
        }
    }

    if (!opt.input) {
        if (!opt.isp) opt.isp = &std::cin;
        if (!opt.ifp) opt.ifp = stdin;
    }
    return i;
}

extern struct options g_opts;

#endif // OPTIONS_HPP

