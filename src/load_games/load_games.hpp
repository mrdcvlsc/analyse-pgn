#pragma once

#include "../chess_game.hpp"

#include <cstddef>
#include <filesystem>
#include <vector>

struct LoadedGames {
    std::vector<ChessGame> games;
    std::size_t unread_game_count = 0; // games in the file that could not be read, and so are not analysed
};

LoadedGames load_games(const std::filesystem::path &pgn_file);
