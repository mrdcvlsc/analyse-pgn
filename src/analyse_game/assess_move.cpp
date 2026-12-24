#include "assess_move.hpp"

#include <cstdlib>

namespace assessment {

namespace {

// how much worse than the engine's best move (in centipawns) a move may be and still get a label
const int EXCELLENT_MAX_LOSS   = 10;  // excellent !! / accurate !!
const int GOOD_MAX_LOSS        = 35;  // good ! / questionable ?
const int INACCURATE_MAX_LOSS  = 70;  // inaccurate ?
const int MISTAKE_MAX_LOSS     = 140; // mistake ??
const int BIG_MISTAKE_MAX_LOSS = 222; // mistake ???; anything worse is a blunder (or a missed win)

// the position status, by the played move's centipawns: above WINNING_SCORE is winning, above ADVANTAGE_SCORE is an
// advantage, and the same below their negatives. below -ADVANTAGE_SCORE the "losing" labels are used.
const int WINNING_SCORE   = 150;
const int ADVANTAGE_SCORE = 115;

// in Label order (Brilliant = 1)
const LabelInfo LABELS[] = {
    {"brilliant !!!", "$1", 1.00}, // ! good move
    {"excellent !!", "", 0.98},
    {"good !", "", 0.97},
    {"missed !??", "$2", 0.75}, // ? poor move
    {"accurate !!!", "$1", 0.80}, // ! good move
    {"accurate !!", "", 0.77},
    {"questionable ?", "", 0.75},
    {"inaccurate ?", "$6", 0.15}, // ?! questionable move
    {"mistake ??", "$2", 0.10},   // ? poor move
    {"mistake ???", "$2", 0.05},  // ? poor move
    {"blunder !??", "$4", 0.01},  // ?? very poor move
};

Status position_status(int player_cp, int player_mate_in) {
    if (player_mate_in > 0 || player_cp > WINNING_SCORE) {
        return Status::Winning;
    } else if (player_mate_in < 0 || player_cp < -WINNING_SCORE) {
        return Status::Losing;
    } else if (player_cp > ADVANTAGE_SCORE) {
        return Status::Advantage;
    } else if (player_cp < -ADVANTAGE_SCORE) {
        return Status::Disadvantage;
    }

    return Status::Uncertain;
}

Label move_label(int player_minus_best_cp, int player_cp, int player_mate_in, int best_mate_in) {
    // the "losing" labels (accurate, questionable) are for positions that are at a disadvantage, the same threshold
    // as the DISADVANTAGE / LOSING status, not for every score <= 0
    const bool losing_position = player_cp < -ADVANTAGE_SCORE;

    if (player_mate_in < 0) { // the player is getting mated
        if (best_mate_in >= 0) {
            return Label::Blunder; // the engine's move did not allow a mate
        } else if (std::abs(player_mate_in) >= std::abs(best_mate_in)) {
            return Label::Accurate3; // delays the mate at least as long as the engine's move: the best defence
        }

        return Label::Mistake3; // gets mated sooner than with the engine's move
    }

    if (player_mate_in > 0) { // the player forces mate
        if (best_mate_in <= 0 || player_mate_in <= best_mate_in) {
            return Label::Brilliant; // at least as fast as the engine's move (or the engine's move did not mate)
        }

        return Label::Missed; // still mates, but slower than the engine's move
    }

    if (best_mate_in < 0) {
        // the engine's best move gets mated, the player's move does not: it is better than the engine's line
        return losing_position ? Label::Accurate3 : Label::Brilliant;
    }

    if (best_mate_in > 0) { // the engine's move forced mate, the player's move does not
        return (player_cp >= 0) ? Label::Missed : Label::Blunder;
    }

    // as good as the engine's best move, or better: the two searches are separate and not deterministic
    if (player_minus_best_cp >= 0) {
        return losing_position ? Label::Accurate3 : Label::Brilliant;
    } else if (player_minus_best_cp > -EXCELLENT_MAX_LOSS) {
        return losing_position ? Label::Accurate2 : Label::Excellent;
    } else if (player_minus_best_cp > -GOOD_MAX_LOSS) {
        return losing_position ? Label::Questionable : Label::Good;
    } else if (player_minus_best_cp > -INACCURATE_MAX_LOSS) {
        return Label::Inaccurate;
    } else if (player_minus_best_cp > -MISTAKE_MAX_LOSS) {
        return Label::Mistake2;
    } else if (player_minus_best_cp > -BIG_MISTAKE_MAX_LOSS) {
        return Label::Mistake3;
    }

    return (player_cp < 0) ? Label::Blunder : Label::Missed; // a losing move, or a missed win
}

} // namespace

const LabelInfo &info(Label label) {
    return LABELS[static_cast<int>(label) - 1];
}

const char *status_text(Status status) {
    switch (status) {
    case Status::Winning:
        return "WINNING";
    case Status::Advantage:
        return "ADVANTAGE";
    case Status::Disadvantage:
        return "DISADVANTAGE";
    case Status::Losing:
        return "LOSING";
    default:
        return "UNCERTAIN";
    }
}

std::string position_nag(Status status, bool white_to_move) {
    switch (status) {
    case Status::Winning:
        return white_to_move ? "$18" : "$19"; // +- / -+
    case Status::Advantage:
        return white_to_move ? "$16" : "$17"; // +/- / -/+
    case Status::Disadvantage:
        return white_to_move ? "$17" : "$16"; // -/+ / +/-
    case Status::Losing:
        return white_to_move ? "$19" : "$18"; // -+ / +-
    default:
        return "$10"; // = an equal position, whoever is to move
    }
}

Assessment assess_move(int player_minus_best_cp, int player_cp, int player_mate_in, int best_mate_in) {
    return {move_label(player_minus_best_cp, player_cp, player_mate_in, best_mate_in),
        position_status(player_cp, player_mate_in)};
}

} // namespace assessment
