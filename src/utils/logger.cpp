#include "logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

std::string get_timestamp() {
    const std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());

    std::ostringstream time;
    time << std::put_time(std::localtime(&now), "%Y-%m-%d+%H:%M:%S");
    return time.str();
}
