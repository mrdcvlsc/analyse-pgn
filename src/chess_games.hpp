#pragma once

#include "analyse_game/assess_move.hpp"

#include <array>
#include <map>
#include <string>
#include <utility>
#include <vector>

struct ChessGame {
    /* -- the two members below are generated in the `load_games` function -- */

    std::vector<std::pair<std::string, std::string>> tags;
    std::vector<std::string> moves;

    /* -- the members below are populated by the `analyse_game` function -- */

    // everything written after a move: its NAGs, its comment and the engine's best-move variation, by move index
    std::map<int, std::string> annotations;
    std::map<int, double> player_move_centipawn; // both player's moves centipawn values.
    std::map<int, double> best_move_centipawn;   // both player's missed best moves centipawn values.
    // how many moves of each player (0 = white, 1 = black) got each label
    std::array<std::map<assessment::Label, int>, 2> label_counts;
    int first_player = 0; // side that makes the first move: 0 = white, 1 = black (from the FEN tag).
};