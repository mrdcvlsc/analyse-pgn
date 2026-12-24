#pragma once

#include "assess_move.hpp"
#include "options.hpp"
#include "search_result.hpp"

#include <string>

// what apgn found out about one move, all from the moving player's point of view
struct MoveAnalysis {
    std::string move_played;           // uci notation, e.g. "e2e4"
    SearchScore played_score;          // the engine's score of the move played
    SearchResult best;                 // the engine's best move, its score and how it continues
    assessment::Assessment assessment; // the label and the position status of the move played
    bool white_to_move;
};

// the text written after a move in the analysed game: its NAGs, its comment and the engine's best-move variation,
// as --move-symbols and --eval-format ask. e.g. with both in apgn mode:
// " { inaccurate ? UNCERTAIN CP:-30 }  (d7d5 { was the best move CP:0, followed by } g1f3 ) "
std::string annotate_move(const MoveAnalysis &analysis, OutputMode move_symbols, OutputMode eval_format);
