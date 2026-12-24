#pragma once

#include "../chess_games.hpp"
#include "options.hpp"
#include "uci_engine.hpp"

#include <string>

// analyses `chess_game` with `engine`: fills in its annotations and statistics, and returns the
// analysed game as text for save_games()
std::string analyse_game(ChessGame &chess_game, UciEngine &engine, const UciOptions &opts);
