#include "assess_move.hpp"

#include <cstdlib>

namespace assessment {

namespace {

// a move gets a label when it is less than this much worse (in centipawns) than the engine's best move
const int EXCELLENT_LOSS_BELOW_CP   = 10;  // excellent !! / accurate !!
const int GOOD_LOSS_BELOW_CP        = 35;  // good ! / questionable ?
const int INACCURATE_LOSS_BELOW_CP  = 70;  // inaccurate ?
const int MISTAKE_LOSS_BELOW_CP     = 140; // mistake ??
const int BIG_MISTAKE_LOSS_BELOW_CP = 222; // mistake ???; anything worse is a blunder (or a missed win)

// the position status, by the played move's centipawns: above WINNING_ABOVE_CP is winning, above
// ADVANTAGE_ABOVE_CP is an advantage, and the same below their negatives. below -ADVANTAGE_ABOVE_CP the "losing"
// labels are used.
const int WINNING_ABOVE_CP   = 150;
const int ADVANTAGE_ABOVE_CP = 115;

// in Label order (Brilliant = 1)
const LabelInfo LABELS[] = {
    {"brilliant !!!", "$1", 1.00}, // ! good move
    {"excellent !!", "", 0.98},
    {"good !", "", 0.97},
    {"missed !??", "$2", 0.75},   // ? poor move
    {"accurate !!!", "$1", 0.80}, // ! good move
    {"accurate !!", "", 0.77},
    {"questionable ?", "", 0.75},
    {"inaccurate ?", "$6", 0.15}, // ?! questionable move
    {"mistake ??", "$2", 0.10},   // ? poor move
    {"mistake ???", "$2", 0.05},  // ? poor move
    {"blunder !??", "$4", 0.01},  // ?? very poor move
};

Status position_status(const SearchScore &played) {
    if (played.mate_in_moves > 0 || played.centipawns > WINNING_ABOVE_CP) {
        return Status::Winning;
    } else if (played.mate_in_moves < 0 || played.centipawns < -WINNING_ABOVE_CP) {
        return Status::Losing;
    } else if (played.centipawns > ADVANTAGE_ABOVE_CP) {
        return Status::Advantage;
    } else if (played.centipawns < -ADVANTAGE_ABOVE_CP) {
        return Status::Disadvantage;
    }

    return Status::Uncertain;
}

Label move_label(const SearchScore &played, const SearchScore &best) {
    const int played_minus_best_cp = played.centipawns - best.centipawns;

    // the "losing" labels (accurate, questionable) are for positions that are at a disadvantage, the same
    // threshold as the DISADVANTAGE / LOSING status, not for every score <= 0
    const bool losing_position = played.centipawns < -ADVANTAGE_ABOVE_CP;

    if (played.mate_in_moves < 0) { // the player is getting mated
        if (best.mate_in_moves >= 0) {
            return Label::Blunder; // the engine's move did not allow a mate
        } else if (std::abs(played.mate_in_moves) >= std::abs(best.mate_in_moves)) {
            return Label::AccurateBest; // delays the mate at least as long as the engine's move: the best defence
        }

        return Label::BigMistake; // gets mated sooner than with the engine's move
    }

    if (played.mate_in_moves > 0) { // the player forces mate
        if (best.mate_in_moves <= 0 || played.mate_in_moves <= best.mate_in_moves) {
            return Label::Brilliant; // at least as fast as the engine's move (or the engine's move did not mate)
        }

        return Label::Missed; // still mates, but slower than the engine's move
    }

    if (best.mate_in_moves < 0) {
        // the engine's best move gets mated, the player's move does not: it is better than the engine's line
        return losing_position ? Label::AccurateBest : Label::Brilliant;
    }

    if (best.mate_in_moves > 0) { // the engine's move forced mate, the player's move does not
        return (played.centipawns >= 0) ? Label::Missed : Label::Blunder;
    }

    // as good as the engine's best move, or better: the two searches are separate and not deterministic
    if (played_minus_best_cp >= 0) {
        return losing_position ? Label::AccurateBest : Label::Brilliant;
    } else if (played_minus_best_cp > -EXCELLENT_LOSS_BELOW_CP) {
        return losing_position ? Label::AccurateNearBest : Label::Excellent;
    } else if (played_minus_best_cp > -GOOD_LOSS_BELOW_CP) {
        return losing_position ? Label::Questionable : Label::Good;
    } else if (played_minus_best_cp > -INACCURATE_LOSS_BELOW_CP) {
        return Label::Inaccurate;
    } else if (played_minus_best_cp > -MISTAKE_LOSS_BELOW_CP) {
        return Label::Mistake;
    } else if (played_minus_best_cp > -BIG_MISTAKE_LOSS_BELOW_CP) {
        return Label::BigMistake;
    }

    return (played.centipawns < 0) ? Label::Blunder : Label::Missed; // a losing move, or a missed win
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

Assessment assess_move(const SearchScore &played, const SearchScore &best) {
    return {move_label(played, best), position_status(played)};
}

} // namespace assessment
