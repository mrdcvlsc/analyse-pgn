#pragma once

#include "../chess_games.hpp"

#include <cstddef>
#include <string>
#include <vector>

struct LoadedGames {
    std::vector<ChessGame> games;
    std::size_t unread_games = 0; // games in the file that could not be read, and so are not analysed
};

LoadedGames load_games(const std::string &filename);