#pragma once

#include <string>

// a search score from the moving player's point of view: centipawns, or a forced mate in N moves (negative when
// the moving player gets mated); a uci engine reports one or the other
struct SearchScore {
    int centipawns    = 0;
    int mate_in_moves = 0;
};

// the engine's answer to one `go` command
struct SearchResult {
    std::string best_move;    // uci notation, e.g. "e2e4", or "e7e8q" for a promotion
    std::string continuation; // the rest of the engine's principal variation after best_move
    SearchScore score;
};
