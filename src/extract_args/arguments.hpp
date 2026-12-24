#pragma once

#include "../analyse_game/options.hpp"

#include <filesystem>
#include <vector>

// everything the command line decides
struct Arguments {
    std::filesystem::path chess_engine_exe;
    std::vector<std::filesystem::path> pgn_files;
    AnalysisOptions options;
};
