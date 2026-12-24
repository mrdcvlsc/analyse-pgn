#pragma once

#include "search_result.hpp"

#include <cstdint>
#include <string>

// how good a move is, decided from the engine's score of the move played and of its own best move
namespace assessment {

// the move-quality labels, in apgn's rank order: the statistics list them in this order
enum class Label : std::uint8_t {
    Brilliant = 1,    // the best move (or better), the position is not lost
    Excellent,        // less than 10 centipawns worse than the best move
    Good,             // less than 35 centipawns worse
    Missed,           // a forced mate or a winning move was missed, the score is still 0 or better
    AccurateBest,     // the best move in a losing position (or the best defence against a mate)
    AccurateNearBest, // less than 10 centipawns worse, in a losing position
    Questionable,     // less than 35 centipawns worse, in a losing position
    Inaccurate,       // less than 70 centipawns worse
    Mistake,          // less than 140 centipawns worse
    BigMistake,       // less than 222 centipawns worse (or mated sooner than with the best defence)
    Blunder,          // a losing move, or one that allows a forced mate
};

// the position after the move, from the moving player's point of view
enum class Status : std::uint8_t {
    Winning,
    Advantage,
    Uncertain,
    Disadvantage,
    Losing,
};

// everything apgn writes or counts for a label, kept in one table
struct LabelInfo {
    const char *text;   // apgn's words, e.g. "blunder !??"
    const char *nag;    // the standard move NAG, e.g. "$4", or "" for none
    double weight;      // the label's share of a perfect move in the accuracy statistic
};

const LabelInfo &info(Label label);

// apgn's word for a status, e.g. "WINNING"
const char *status_text(Status status);

// the standard position NAG for a status, converted to white's point of view (position NAGs always are)
std::string position_nag(Status status, bool white_to_move);

struct Assessment {
    Label label;
    Status status;
};

// `played` is the engine's score of the move played and `best` the one of its own best move, both from the moving
// player's point of view
Assessment assess_move(const SearchScore &played, const SearchScore &best);

} // namespace assessment
