#pragma once

#include <cstdint>
#include <string>

// how good a move is, decided from the engine's score of the move played and of its own best move
namespace assessment {

// the move-quality labels, in apgn's rank order: the statistics list them in this order
enum class Label : std::uint8_t {
    Brilliant = 1, // the best move (or better), the position is not lost
    Excellent,     // less than 10 centipawns worse than the best move
    Good,          // less than 35 centipawns worse
    Missed,        // a forced mate or a winning move was missed, the player is still winning
    Accurate3,     // the best move in a losing position (or the best defence against a mate)
    Accurate2,     // less than 10 centipawns worse, in a losing position
    Questionable,  // less than 35 centipawns worse, in a losing position
    Inaccurate,    // less than 70 centipawns worse
    Mistake2,      // less than 140 centipawns worse
    Mistake3,      // less than 222 centipawns worse (or mated sooner than with the best defence)
    Blunder,       // a losing move, or one that allows a forced mate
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

// player_minus_best_cp: the played move's centipawns minus the best move's; player_cp: the played move's
// centipawns; player_mate_in / best_mate_in: the played / best move's forced mate in N moves, negative when the
// moving player gets mated, 0 when there is none
Assessment assess_move(int player_minus_best_cp, int player_cp, int player_mate_in, int best_mate_in);

} // namespace assessment
