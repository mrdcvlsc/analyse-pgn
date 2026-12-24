#pragma once

#include "assess_move.hpp"

#include <array>
#include <map>
#include <string>
#include <vector>

// the analysed moves of one player
struct PlayerAnalysis {
    std::map<assessment::Label, int> label_counts; // how many moves got each label
    std::vector<int> centipawns;                   // the score of each move
};

// what apgn found out about one game
struct GameAnalysis {
    // everything written after each move: its NAGs, its comment and the engine's best-move variation. "" for a
    // move that gets none of it.
    std::vector<std::string> annotations;

    std::array<PlayerAnalysis, 2> players; // white, black
};
