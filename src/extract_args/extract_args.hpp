#pragma once

#include "../analyse_game/options.hpp"

#include <filesystem>
#include <vector>

struct Arguments {
    std::filesystem::path chess_engine_exe;
    std::vector<std::filesystem::path> pgn_files;
    AnalysisOptions options;
};

// reads the command line and prints the values that are used. throws std::invalid_argument when something in it is wrong.
Arguments extract_args(int argc, char *argv[]);
