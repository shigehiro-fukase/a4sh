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
#include "CuiPromptStd.hpp"

namespace CuiPrompt {

// グローバル状態管理
CuiPromptStd g_CuiPromptStd;


int CuiPromptStd::init(const char *dict_file, const char *hist_file) {
    CuiPromptInterface::init(dict_file, hist_file);
    return 0;
}
int CuiPromptStd::end(void) {
    return 0;
}
static int local_getline(std::istream &is, std::string &s) {
    int ret = 0;
    if (&is == &std::cin) {
        ret = wait_for_input();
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

int CuiPromptStd::get_line(std::string &s) {
    std::cout << this->PSx << std::flush;
    int ret = local_getline(std::cin, s);
    if (ret < 0) return ret;
    return 0;
}
int CuiPromptStd::history_add(const std::string &input) {
    (void)input;
    return 0;
}
// 履歴ファイルの保存
int CuiPromptStd::history_save(void) {
    return 0;
}
int CuiPromptStd::usage(bool detail_hist, bool detail_dict) {
    std::cout << this->lib_name << ": REPL with self-learning dictionary" << std::endl;
    std::cout << std::endl;
    if (detail_hist) {
    }
    if (detail_dict) {
        std::cout << "[Dictionary Management Commands]" << std::endl;
        std::cout << "- List registered entries" << std::endl;
        std::cout << "    :list" << std::endl;
        std::cout << "- Manual registration" << std::endl;
        std::cout << "    :set [cmd] [is_file(0 or 1)] [Hint] [sub1] [sub2]..." << std::endl;
        std::cout << "- Delete" << std::endl;
        std::cout << "    :del [cmd]" << std::endl;
        std::cout << std::endl;
    }
    return 0;
}

}; // namespace CuiPrompt

