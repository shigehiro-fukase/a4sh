#pragma once
#ifndef UTIL_RESTART_HPP
#define UTIL_RESTART_HPP

#include <iostream>
#include <unistd.h>
#include <vector>
#include <string>
#include <cstring>
#include <fcntl.h>
#include <dirent.h>
#include <limits.h>

#include "UtilExec.hpp"

namespace util {

// Function to retrieve the absolute path of the current executable
static inline std::string get_self_path(void) {
    char buffer[PATH_MAX];
    // /proc/self/exe is a symbolic link to the current executable
    ssize_t len = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (len != -1) {
        buffer[len] = '\0';
        return std::string(buffer);
    }
    return "";
}

static inline void set_cloexec_for_all_fds() {
    // Open the directory containing the list of the process's file descriptors (FDs)
    DIR* dir = opendir("/proc/self/fd");
    if (!dir) {
        perror("Failed to opendir(/proc/self/fd)");
        return;
    }

    struct dirent* entry;
    // Loop through entries in the directory (strings representing FD numbers)
    while ((entry = readdir(dir)) != nullptr) {
        // Ignore "." and ".."
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        // Convert the string to an integer (FD)
        int fd = std::stoi(entry->d_name);

        // Exclude the FD used to open /proc/self/fd itself, as well as standard I/O (0, 1, 2)
        if (fd == dirfd(dir) || fd == STDIN_FILENO || fd == STDOUT_FILENO || fd == STDERR_FILENO) {
            continue;
        }

        // Get current flags
        int flags = fcntl(fd, F_GETFD);
        if (flags == -1) {
            continue; // Skip if already closed or if an error occurred
        }

        // Add and set the FD_CLOEXEC flag
        if (fcntl(fd, F_SETFD, flags | FD_CLOEXEC) == -1) {
            std::cerr << "Failed to set FD_CLOEXEC for FD " << fd << std::endl;
        }
    }

    closedir(dir);
}

static inline int restart_self(const std::string &self_path, int argc, const char* argv[]) {
    // Use the "original path" saved at startup
    if (self_path.empty()) {
        std::cerr << "Error: No saved path available." << std::endl;
        return -1;
    }

    std::cout << "Restarting with new binary [" << self_path << "]" << std::endl;

    // Prepare the argument list (NULL required at the end)
    std::vector<std::string> args;
    args.push_back(self_path);
    for (int i=1; i<argc; ++i) {
        args.push_back(argv[i]);
    }
    // args.push_back(nullptr);

    set_cloexec_for_all_fds();

    // Replace the process with the new executable
    // If successful, this function will not return (as the process is replaced)
    // Execute using the saved path
    exec_vs(args);

    // If execv returns, an error occurred
    perror("execv failed");
    return -1;
}

#if 0
// Store the correct path immediately after startup in a global variable or within main
int main(int argc, char* argv[]) {
    std::string self_path;

    // Determine and save the path *before* the file is overwritten
    self_path = get_self_path(); 

    std::cout << "Program started. PID: " << getpid() << std::endl;
    std::cout << "Saved path: " << self_path << std::endl;

    std::cout << "Press Enter to restart..." << std::endl;
    std::cin.get();

    // Perform restart
    restart_self(self_path, argc, argv);

    return 1;
}
#endif

}; // namespace util

#endif // UTIL_RESTART_HPP
