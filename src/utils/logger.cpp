#include "logger.hpp"

#include "messages.hpp"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>

void debug_log(const char *source_file, int source_line, const std::string &message) {
    const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());

    // the time as "2025-01-31+13:45:59"
    std::cout << std::put_time(std::localtime(&now), "%Y-%m-%d+%H:%M:%S") << '['
              << std::filesystem::path(source_file).filename().string() << ':' << source_line
              << "]: " << printable_lines(message) << '\n';
}
