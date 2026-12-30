#include <signal.h>
#include <unistd.h>
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <thread>

#include "Util.hpp"
#include "Options.hpp"
#include "InputOutput.hpp"
#include "ReplErrorListener.hpp"
#include "ShellContext.hpp"
#include "AstVisitor.hpp"
#include "CuiPrompt.hpp"

using namespace a4sh;

struct options g_opts;

int program_argc = 0;
const char **program_argv = nullptr;
std::string program_path = "";
const std::chrono::system_clock::time_point program_start_time = std::chrono::system_clock::now();
const std::chrono::steady_clock::time_point program_steady_time = std::chrono::steady_clock::now();

std::string inputBuffer = "";
volatile sig_atomic_t isMoreInputNeeded = 0;
volatile sig_atomic_t g_signal_received = 0;

void signal_handler(int signum) {
    g_signal_received = 1;

    if (g_opts.x_debug > 2) {
        char msg[64];
        sprintf(msg, "\nSignal %d catched\n", signum);
        int ret = write(STDOUT_FILENO, msg, strlen(msg));
        (void)ret;
    } else {
        const char *msg = "\n";
        int ret = write(STDOUT_FILENO, msg, strlen(msg));
        (void)ret;
    }

    // clean-up for next input
    inputBuffer = "";
    isMoreInputNeeded = 0;
}

int signal_register(void) {
    static struct sigaction sa;

    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGINT, &sa, NULL) < 0) {
        perror("Failed register sigaction");
        return 1;
    }

    CuiPrompt::set_signal_check_callback([]() {
        return g_signal_received != 0;
    });

    return 0;
}

void message(void) {
    std::cout << "Select REPL type:" << std::endl;
    std::cout << "0: Std(istream)" << std::endl;
    std::cout << "1: Libedit" << std::endl;
    std::cout << "2: Linenoise" << std::endl;
    std::cout << "3: Replxx" << std::endl;
    std::cout << "0-3? > " << std::flush;
}
CuiPrompt::LibraryType set_type(int c) {
    CuiPrompt::LibraryType type = CuiPrompt::LibraryType::LibUnknown;
    if (c == '0') {
        type = CuiPrompt::LibraryType::LibStd;
    } else if (c == '1') {
        type = CuiPrompt::LibraryType::LibEdit;
    } else if (c == '2') {
        type = CuiPrompt::LibraryType::LibLinenoise;
    } else if (c == '3') {
        type = CuiPrompt::LibraryType::LibReplxx;
    }
    return type;
}

enum class CodeSource {
    None = 0,
    String = 1,
    File = 2,
};
static bool get_code(struct options& opt, std::string &code, enum CodeSource &source) {
    source = CodeSource::None;
    if (opt.input_string) { // input from string "-c"
        code = opt.input;
        code += "\n";
        source = CodeSource::String;
        return true;
    } else if (opt.input && (opt.isp || opt.ifp)) {
        bool b;
        b = ::get_file(*opt.isp, code);
        if (b) source = CodeSource::File;
        return b;
    }
    return false;
}

int main(int argc, const char **argv) {
    int retval = EXIT_SUCCESS;
    program_argc = argc;
    program_argv = argv;
    program_path = util::get_self_path();

    if ((retval = parse_options(g_opts, argc, argv)) < 0) {
        std::cerr << "Error: parse options" << std::endl;
        return EXIT_FAILURE;
    }

    // Whether it is a login shell
    const char *a0 = argv[0];
    if (*a0 == '-') {
        g_opts.login = 1;
    }

    std::string code;
    ShellContext shctx;
    enum CodeSource cs;

    retval = shctx.load_rcfiles(argc, argv, g_opts);
    if (retval != 0) {
        return retval;
    }

    if (get_code(g_opts, code, cs)) {
        XOUT(xout_debug) << "one-shot from "
            << ( (cs == CodeSource::String) ? "string (-c)" : "" )
            << ( (cs == CodeSource::File) ? "file: \"" : "" )
            << ( (cs == CodeSource::File) ? g_opts.input : "" )
            << ( (cs == CodeSource::File) ? "\"" : "" )
            << std::endl;
        std::vector<std::string> args(argv, argv + argc);
        retval = shctx.exec_source(code, args);
        return retval;
    }

    // Enter into REPL
    signal_register();

    if (g_opts.isp == &std::cin) {
        CuiPrompt::LibraryType cuiPromptType = CuiPrompt::LibraryType::LibUnknown;
        if (g_opts.x_repl != 0) {
            cuiPromptType = static_cast<CuiPrompt::LibraryType>(g_opts.x_repl);
        }

        if ((cuiPromptType == CuiPrompt::LibraryType::LibUnknown) && (g_opts.x_select_repl)) {
            while (true) {
                message();
                int c = std::getchar();
                cuiPromptType = set_type(c);
                if (cuiPromptType != CuiPrompt::LibraryType::LibUnknown) break;
            }
        }
        if (cuiPromptType != CuiPrompt::LibraryType::LibUnknown) {
            int ret;
            if (g_opts.x_repl_dict.empty() && g_opts.x_repl_hist.empty()) {
                ret = shctx.cui_prompt_init(cuiPromptType);
            } else if (!g_opts.x_repl_dict.empty() && !g_opts.x_repl_hist.empty()) {
                ret = shctx.cui_prompt_init(cuiPromptType
                        , g_opts.x_repl_dict, g_opts.x_repl_hist);
            } else if (!g_opts.x_repl_dict.empty() && g_opts.x_repl_hist.empty()) {
                ret = shctx.cui_prompt_init(cuiPromptType, g_opts.x_repl_dict);
            } else if (g_opts.x_repl_dict.empty() && !g_opts.x_repl_hist.empty()) {
                ret = shctx.cui_prompt_init(cuiPromptType
                        , std::nullopt, g_opts.x_repl_hist);
            }
            if (ret < 0) return EXIT_FAILURE;
            // shctx.cuiPrompt->usage();
        }
    }

    shctx.REPL = 1;
    while (shctx.REPL) {
        shctx.prepare_input();
        if (isMoreInputNeeded) XOUT(xout_debug)
            << "isMoreInputNeeded=" << isMoreInputNeeded
            << " inputBuffer=\"" << util::trimmed(inputBuffer) << "\""
            << std::endl;

        if (isMoreInputNeeded) {
            shctx.set_PSn(2);
        } else {
            shctx.set_PSn(1);
        }

        std::string line;
        int ret;
        if ((g_opts.isp == &std::cin) && (shctx.cuiPrompt != nullptr)) {
            ret = shctx.cuiPrompt->get_line(line);
        } else {
            std::cout << shctx.get_PS() << std::flush;
            ret = ::get_line(*g_opts.isp, line);
            // ret  0:success <0:signal interrupted >0:error
        }

        if (g_signal_received) {
            inputBuffer = "";
            isMoreInputNeeded = 0;
            g_signal_received = 0;
            std::cin.clear();
            std::cout << std::flush;
            continue;
        } else if (ret == -1) {
            // Ctrl-D (EOF), stream closed
            break;
        } else if (ret < 0) {
            inputBuffer = "";
            isMoreInputNeeded = 0;
            std::cin.clear();
            std::cout << std::flush;
            continue;
        } else if (ret != 0) {
            break;
        }

        inputBuffer += line + "\n";

        if (util::trimmed(inputBuffer).empty()) {
            inputBuffer = "";
            continue;
        }

        // Check syntax
        ReplErrorListener errorListener;
        parseCheck(inputBuffer, errorListener);

        if (errorListener.isMissingMoreInput()) {
            XOUT(xout_trace) << std::endl;
            XOUT(xout_debug) << "errorListener.isMissingMoreInput()="
                << errorListener.isMissingMoreInput() << std::endl;
            isMoreInputNeeded = 1;
        } else if (errorListener.hasOtherErrors()) {
            std::cerr << "Syntax Error: " << errorListener.getErrorMessage() << std::endl;
            if (g_opts.x_sexpr > 1) {
                AstVisitor av(shctx);
                av.parse(inputBuffer);
                std::cout << av.toStringTree() << std::endl;
            }
            inputBuffer = "";
            isMoreInputNeeded = 0;
        } else if (!util::trimmed(inputBuffer).empty()) {
            XOUT(xout_trace) << std::endl;
            XOUT(xout_debug) << "[Success] Parsed successfully!"
                << " \"" << util::trimmed(inputBuffer) << "\""
                << std::endl;

            // TODO: Visitor call
            AstVisitor av(shctx);
            av.parse(inputBuffer);
            if (g_opts.x_sexpr) {
                std::cout << av.toStringTree() << std::endl;
            }
            av.visit(av.parse_tree);

            if ((g_opts.isp == &std::cin) && (shctx.cuiPrompt != nullptr)) {
                std::string input(util::trimmed(inputBuffer));
                shctx.cuiPrompt->dictionary_add(input);
                shctx.cuiPrompt->history_add(input);
            }

            // clean-up for next input
            inputBuffer = "";
            isMoreInputNeeded = 0;
        }
    }
    XOUT(xout_debug) << "shctx.REPL=" << shctx.REPL << std::endl;

    if ((g_opts.isp == &std::cin) && (shctx.cuiPrompt != nullptr)) {
        // ファイルの保存
        std::cout << "Saving files" << std::endl;
        std::cout << "  history: \"" << shctx.cuiPrompt->history_file << "\"" << std::endl;
        shctx.cuiPrompt->history_save();
        std::cout << "  dictionary: \"" << shctx.cuiPrompt->dictionary_file << "\"" << std::endl;
        shctx.cuiPrompt->dictionary_save();
        shctx.cuiPrompt->end();
    }
    std::cout << "Quit \"" << program_path << "\", bye!" << std::endl;

    return shctx.exit_status;
}

