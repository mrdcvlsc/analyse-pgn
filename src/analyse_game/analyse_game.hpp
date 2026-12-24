#pragma once

#include "../chess_game.hpp"
#include "game_analysis.hpp"
#include "options.hpp"
#include "search_result.hpp"

#include <functional>
#include <string>

// searches the position of a uci `position` command, only the move `search_move` when it is not empty. it is a
// chess engine in apgn itself (see UciEngine::search), and can be anything else in a test.
using Search = std::function<SearchResult(const std::string &position_command, const std::string &search_move)>;

// analyses the moves of `game` that `options` asks for, and prints the progress
GameAnalysis analyse_game(const ChessGame &game, const Search &search, const AnalysisOptions &options);
