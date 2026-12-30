#pragma once
#ifndef UTIL_TIME_HPP
#define UTIL_TIME_HPP

#include <stdint.h>
#include <cstring>
#include <string>
#include <string_view>
#include <iostream>
#include <chrono>
#include <unistd.h>
#include <limits.h>

namespace util {

static inline double get_elapsed_seconds(const std::chrono::steady_clock::time_point start_time) {
    auto current_time = std::chrono::steady_clock::now();
    std::chrono::duration<double> elapsed = current_time - start_time;
    return elapsed.count();
}
static inline std::string elapsed_time_string(const std::chrono::steady_clock::time_point start_time) {
    auto current_time = std::chrono::steady_clock::now();
    auto duration = current_time - start_time;
    auto total_ms = std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();
    auto hours = total_ms / (1000 * 60 * 60);
    auto minutes = (total_ms / (1000 * 60)) % 60;
    auto seconds = (total_ms / 1000) % 60;
    auto milliseconds = total_ms % 1000;

    std::stringstream ss;
    ss << hours << "h " 
        << minutes << "m " 
        << seconds << "s." 
        << milliseconds << "ms";
    ss.flush();
    return ss.str();
}

}; // namespace util

#endif // UTIL_TIME_HPP

