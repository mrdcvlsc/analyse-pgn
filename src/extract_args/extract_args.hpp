#pragma once

#include "../analyse_game/analyse_game.hpp"
#include "../utils/logger.hpp"

#include <filesystem>
#include <utility>
#include <vector>

struct ArgPaths {
    std::filesystem::path chess_engine_exe;
    std::vector<std::filesystem::path> chess_pgn_files;
};

std::pair<ArgPaths, UciOptions> extract_args(int argc, char *argv[]);