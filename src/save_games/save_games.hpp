#pragma once

#include <cstddef>
#include <filesystem>
#include <string>

// writes `game_count` analysed games to `output_file` in standard notation, and returns how many of them
// pgn-extract rejected (and so left out of the file). throws std::runtime_error when the file cannot be written.
std::size_t save_games(const std::filesystem::path &output_file,
    const std::string &long_algebraic_games,
    std::size_t game_count);
