#include <signal.h>
#include <unistd.h>
#include <poll.h>
#include <errno.h>

#include "CuiPrompt.hpp"

namespace CuiPrompt {

static SignalCheckCallback g_check_signal = nullptr;

void set_signal_check_callback(SignalCheckCallback cb) {
    g_check_signal = cb;
}

int wait_for_input(void) {
    struct pollfd pfd;
    pfd.fd = STDIN_FILENO;
    pfd.events = POLLIN;
    int ret = -1;
    while (true) {
        // poll wait input or signal, TIMEOUT:-1 (infinite)
        // changed timeout: -1 -> 100ms
        ret = poll(&pfd, 1, 100);
        // If TIMEOUT=-1, an infinite wait can occur if a signal is received
        // in the interval between passing the `g_check_signal` check and calling `poll()`.

        if (ret < 0) {
            if (errno == EINTR && g_check_signal) {
                // Ctrl-C interrupt
                // g_signal_received = 0;
                // to be continued to next input
                break;
            }
            return 1;
        }

        if (pfd.revents & POLLIN) {
            ret = 0;
            break; // success
        }
    }
    return ret;
}

}; // namespace CuiPrompt

