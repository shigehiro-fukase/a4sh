#pragma once
#ifndef INPUTOUTPUT_HPP
#define INPUTOUTPUT_HPP

#include <signal.h>
#include <unistd.h>
#include <cstdlib>
#include <istream>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>

#include "Options.hpp"


class nullbuf : public std::streambuf {
protected:
    int overflow(int c) override {
        return c; // trash
    }
};
extern std::ostream cnull;

class OptStreamBuf : public std::streambuf {
private:
    std::ostream &os;
    bool is_line_head = true;
    int *optptr = nullptr;
    const char *prefix = nullptr;
public:
    OptStreamBuf(std::ostream &os_ref, int *option_ptr, const char *prefix_ptr=nullptr) :
        os(os_ref), optptr(option_ptr), prefix(prefix_ptr)
    {
    }
    bool is_enable(void) {
        return (optptr && (*optptr > 0)) ? true : false;
    }
protected:
    int_type overflow(int_type c) override {
        if (c != traits_type::eof()) {
            if (is_enable()) {
                if (is_line_head && prefix) {
                    os << prefix;
                    is_line_head = false;
                }

                char ch = static_cast<char>(c);
                os << ch;

                if ((ch == '\r') || (ch == '\n')) {
                    is_line_head = true;
                }
            }
        }
        return c;
    }

    std::streamsize xsputn(const char* s, std::streamsize n) override {
        if (!is_enable()) {
            return 0;
        }
        for (std::streamsize i = 0; i < n; ++i) {
            if (overflow(traits_type::to_int_type(s[i])) == traits_type::eof()) {
                return i;
            }
        }
        return n;
    }
};
class OptOstream : public std::ostream {
private:
    OptStreamBuf &buf;
public:
    OptOstream(OptStreamBuf &OSB) :
        std::ostream(&OSB), buf(OSB)
    {}
    
    OptStreamBuf* rdbuf() const {
        return const_cast<OptStreamBuf*>(&buf);
    }
};

extern OptOstream xout_trace;
extern OptOstream xout_debug;

#define XSTREAM(x) ((x.rdbuf()->is_enable()) ? x : cnull)
#if defined(__FILE_NAME__)
#define XOUT(x, ...) XSTREAM(x) << __FILE_NAME__ << ":" << __LINE__ << ":" << __func__ << ": "
#else // !defined(__FILE_NAME__)
#define XOUT(x, ...) XSTREAM(x) << __LINE__ << ":" << __func__ << ": "
#endif

extern bool get_file(std::istream &is, std::string &s);
extern int get_line(std::istream &is, std::string &s);
extern bool get_file(FILE *fp, std::string &s);
extern int get_line(FILE *fp, std::string &s);

#endif // INPUTOUTPUT_HPP

