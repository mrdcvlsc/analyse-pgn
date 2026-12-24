#include "analyse_game.hpp"

#include "annotate_move.hpp"
#include "assess_move.hpp"

#include "../utils/logger.hpp"
#include "../utils/pawns_text.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>

namespace {

// where a game starts: a custom position (SetUp/FEN tags) can have black to move first
struct StartPosition {
    std::string uci_text = "startpos"; // as in a uci `position` command
    Side side_to_move    = Side::White;
};

StartPosition start_position(const ChessGame &game) {
    StartPosition start;

    for (const auto &[tag, value] : game.tags) {
        if (tag == "FEN") {
            std::istringstream fen_fields(value);
            std::string piece_placement, side_to_move;
            fen_fields >> piece_placement >> side_to_move;

            start.uci_text     = "fen " + value;
            start.side_to_move = (side_to_move == "b") ? Side::Black : Side::White;
        }
    }

    return start;
}

// pgn-extract writes promotions as "b7a8Q", uci engines use (and answer with) a lowercase piece: "b7a8q".
std::string to_uci_move(std::string move) {
    if (move.size() == 5) {
        move[4] = static_cast<char>(std::tolower(static_cast<unsigned char>(move[4])));
    }

    return move;
}

// --stop-at-score: a game is decided once the player who just moved has a forced mate, or the score of the move
// played reaches the limit. a mate that the engine's best move would have forced, but the player missed, leaves
// the game open, and so does a move that allows the opponent a mate: the opponent can still miss it, and if they
// play it, the analysis stops on their move. prints why the analysis stops.
bool game_is_decided(const SearchScore &played, int stop_at_score_cp, bool white_to_move, int move_number) {
    if (played.mate_in_moves > 0) {
        std::cout << "\nforced mate found on move " << move_number << ", skipping the rest of this game\n";
        return true;
    }

    if (std::abs(played.centipawns) >= stop_at_score_cp) {
        const int white_view_cp = white_to_move ? played.centipawns : -played.centipawns;

        std::cout << "\nscore reached " << pawns_text(white_view_cp, true)
                  << " pawns from white's point of view on move " << move_number
                  << ", skipping the rest of this game\n";
        return true;
    }

    return false;
}

// --min-loss: a move that is less than `min_loss_cp` centipawns worse than the engine's best move is left
// unannotated. a move involving a forced mate is always annotated, because a centipawn loss says nothing about it.
bool is_worth_annotating(const SearchScore &played, const SearchScore &best, int min_loss_cp) {
    const bool mate_involved = played.mate_in_moves != 0 || best.mate_in_moves != 0;

    return min_loss_cp <= 0 || mate_involved || best.centipawns - played.centipawns >= min_loss_cp;
}

} // namespace

GameAnalysis analyse_game(const ChessGame &game, const Search &search, const AnalysisOptions &options) {
    GameAnalysis analysis;
    analysis.annotations.resize(game.moves.size());

    const auto start = start_position(game);
    // plies are counted from white's move 1
    const int first_side_ply = (start.side_to_move == Side::White) ? 0 : 1;

    // the moves played so far are appended to this command, it is sent for every search
    std::string position_command = "position " + start.uci_text + " moves";
    position_command.reserve(position_command.size() + game.moves.size() * 6);

    // start_on_move and until_move are move numbers (start_on_move 0 and 1 both mean "from the first move"), and
    // each move is two plies
    const int first_analysed_ply = std::max(0, options.start_on_move - 1) * 2;
    const int end_ply = static_cast<int>(std::min<std::ptrdiff_t>(std::ssize(game.moves), options.until_move * 2));

    for (int ply = 0; ply < end_ply; ply++) {
        std::cout << "\r" << 100.0 * ply / static_cast<double>(game.moves.size()) << "%...";

        const auto side          = static_cast<Side>((ply + first_side_ply) % 2);
        const bool white_to_move = side == Side::White;
        const auto move          = to_uci_move(game.moves[ply]);

        const bool should_analyse =
            ply >= first_analysed_ply && (options.player_filter == Side::Both || options.player_filter == side);

        if (should_analyse) {
            const auto best     = search(position_command, "");
            const auto played   = (move == best.best_move) ? best.score : search(position_command, move).score;
            const auto assessed = assessment::assess_move(played, best.score);

            DEBUG_LOG("move " + move + ": " + std::to_string(played.centipawns) + " cp / mate " +
                      std::to_string(played.mate_in_moves) + ", best " + best.best_move + ": " +
                      std::to_string(best.score.centipawns) + " cp / mate " +
                      std::to_string(best.score.mate_in_moves));

            // the statistics count every analysed move, also one that --min-loss leaves unannotated
            auto &player = analysis.players.at(white_to_move ? 0 : 1);
            player.label_counts[assessed.label]++;
            player.centipawns.push_back(played.centipawns);

            if (is_worth_annotating(played, best.score, options.min_loss_cp)) {
                analysis.annotations[ply] = annotate_move({move, played, best, assessed, white_to_move},
                    options.move_symbols, options.eval_format);
            }

            // --stop-at-score: the game is decided, stop analysing the rest of it. the remaining moves stay in the
            // output without an annotation, and the next game in the file is analysed as usual.
            const int move_number = (ply + first_side_ply) / 2 + 1;

            if (options.stop_at_score_cp > 0 &&
                game_is_decided(played, options.stop_at_score_cp, white_to_move, move_number)) {
                break;
            }
        }

        position_command += " " + move;
    }

    std::cout << '\n';
    return analysis;
}
