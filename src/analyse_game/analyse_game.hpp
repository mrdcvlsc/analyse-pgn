#pragma once

#include "../chess_games.hpp"
#include "options.hpp"

#include <filesystem>
#include <string>

// analyses `chess_game` with the uci engine `chess_engine`: fills in its annotations and statistics, and returns the
// analysed game as text for save_games()
std::string analyse_game(ChessGame &chess_game, const std::filesystem::path &chess_engine, const UciOptions &opts);
