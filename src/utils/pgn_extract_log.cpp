#include "pgn_extract_log.hpp"

#include "messages.hpp"

#include <fstream>
#include <iostream>
#include <random>
#include <system_error>

PgnExtractLog::PgnExtractLog()
    : path_(std::filesystem::temp_directory_path() /
            ("apgn-pgn-extract-" + std::to_string(std::random_device{}()) + ".log")) {
}

PgnExtractLog::~PgnExtractLog() {
    std::error_code ignored; // nothing useful can be done about a temporary file that cannot be deleted
    std::filesystem::remove(path_, ignored);
}

std::vector<std::string> PgnExtractLog::show() const {
    std::vector<std::string> lines;
    std::ifstream file(path_);
    std::string line;

    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        std::cerr << printable(line) << '\n';
        lines.push_back(line);
    }

    return lines;
}
