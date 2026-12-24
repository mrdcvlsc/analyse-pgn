#include "annotate_move.hpp"

#include "../utils/pawns_text.hpp"

namespace {

// a standard [%eval] tag for the position after the move, as lichess writes it: pawns from white's point of view
// ("[%eval 0.25]"), or "#n" for a forced mate in n moves ("[%eval #3]", negative when black mates). apgn's scores
// are the engine's, for the moving player and counting the move itself: they are flipped for black's moves, and a
// mate the moving player gives has one move fewer left after the move. a move that delivers mate gets no tag,
// since the game is over.
std::string eval_tag(const SearchScore &score, bool white_to_move) {
    const int white_view_sign = white_to_move ? 1 : -1;

    if (!score.centipawns && score.mate_in_moves) {
        // a mate against the moving player is still that many moves away after the move
        const int moves_left = (score.mate_in_moves > 0) ? score.mate_in_moves - 1 : score.mate_in_moves;

        if (moves_left == 0) {
            return "";
        }

        return " [%eval #" + std::to_string(moves_left * white_view_sign) + "]";
    }

    return " [%eval " + pawns_text(score.centipawns * white_view_sign) + "]";
}

// apgn's own score text, from the moving player's point of view: " CP:25", or " MATE_IN:3" for a forced mate
std::string score_text(const SearchScore &score) {
    return (!score.centipawns && score.mate_in_moves) ? (" MATE_IN:" + std::to_string(score.mate_in_moves))
                                                      : (" CP:" + std::to_string(score.centipawns));
}

// a search score as one comparable number, from the moving player's point of view: giving mate beats any
// centipawn score (sooner is better), being mated is worse than any centipawn score (later is better)
int comparable_score(const SearchScore &score) {
    const int mate_score = 100'000;

    if (score.mate_in_moves > 0) {
        return mate_score - score.mate_in_moves;
    } else if (score.mate_in_moves < 0) {
        return -mate_score - score.mate_in_moves;
    }

    return score.centipawns;
}

} // namespace

std::string annotate_move(const MoveAnalysis &analysis, OutputMode move_symbols, OutputMode eval_format) {
    const auto &label  = assessment::info(analysis.assessment.label);
    const auto &played = analysis.played_score;
    const auto &best   = analysis.best;

    std::string annotation;

    // --move-symbols: the NAGs belong right after the move, before any comment
    if (move_symbols != OutputMode::Apgn) {
        if (*label.nag != '\0') {
            annotation += std::string(" ") + label.nag;
        }

        annotation += " " + assessment::position_nag(analysis.assessment.status, analysis.white_to_move);
    }

    // what goes inside the comment's braces. it can be empty: a move that delivers mate has no eval tag, so with
    // both std modes nothing is left, and then no comment is written at all
    std::string move_text;

    // --eval-format: the tag goes at the start of the comment, where readers expect it
    if (eval_format != OutputMode::Apgn) {
        move_text += eval_tag(played, analysis.white_to_move);
    }

    // in std mode the NAGs above replace apgn's own words
    if (move_symbols != OutputMode::Std) {
        move_text +=
            std::string(" ") + label.text + " " + assessment::status_text(analysis.assessment.status);
    }

    // in std mode the tag above replaces apgn's own score text
    if (eval_format != OutputMode::Std) {
        move_text += score_text(played);
    }

    annotation += move_text.empty() ? std::string(" ") : (" {" + move_text + " } ");

    // the engine's move is shown as the alternative, unless the move played scored better: the two searches are
    // separate, so the engine's own line can turn out worse (even into a mate)
    const bool engine_move_is_better_or_equal = comparable_score(best.score) >= comparable_score(played);

    if (analysis.move_played != best.best_move && engine_move_is_better_or_equal) {
        std::string best_text;

        if (eval_format != OutputMode::Apgn) {
            best_text += eval_tag(best.score, analysis.white_to_move);
        }

        // in std mode the NAGs replace apgn's words here too: the parentheses already mark the variation as the
        // alternative, so only its score is written
        const bool apgn_words = move_symbols != OutputMode::Std;

        if (apgn_words) {
            best_text += " was the best move";
        }

        if (eval_format != OutputMode::Std) {
            best_text += score_text(best.score);
        }

        if (apgn_words) {
            best_text += ", followed by";
        }

        annotation += " (" + best.best_move + (best_text.empty() ? std::string() : (" {" + best_text + " }")) +
                      " " + best.continuation + " ) ";
    }

    return annotation;
}
