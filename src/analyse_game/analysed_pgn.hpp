#pragma once

#include "../chess_game.hpp"
#include "game_analysis.hpp"

#include <string>

// the analysed game in long algebraic notation, as pgn-extract reads it back: its tags, then every move followed
// by its annotation (if it has one), then the result
std::string analysed_pgn(const ChessGame &game, const GameAnalysis &analysis);
