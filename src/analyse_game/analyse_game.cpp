#include "analyse_game.hpp"

#include "analysed_pgn.hpp"
#include "annotate_move.hpp"
#include "assess_move.hpp"
#include "uci_engine.hpp"

#include "../utils/logger.hpp"
#include "../utils/pawns_text.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>

namespace {

// pgn-extract writes promotions as "b7a8Q", uci engines use (and answer with) a lowercase piece: "b7a8q".
std::string to_uci_move(std::string move) {
    if (move.size() == 5) {
        move[4] = static_cast<char>(std::tolower(static_cast<unsigned char>(move[4])));
    }

    return move;
}

// --stop-at-score: a game is decided once the player who just moved has a forced mate, or the score of the move
// played reaches the limit. a mate that the engine's best move would have forced, but the player missed, leaves the
// game open, and so does a move that allows the opponent a mate: the opponent can still miss it, and if they play
// it, the analysis stops on their move. prints why the analysis stops.
bool game_is_decided(const SearchScore &played, int stop_at_score_cp, bool white_to_move, int move_number) {
    if (played.mate_in_moves > 0) {
        std::cout << "\nforced mate found on move " << move_number << ", skipping the rest of this game\n";
        return true;
    }

    if (std::abs(played.centipawns) >= stop_at_score_cp) {
        const int white_view_cp = white_to_move ? played.centipawns : -played.centipawns;

        std::cout << "\nscore reached " << pawns_text(white_view_cp, true) << " pawns from white's point of view on move "
                  << move_number << ", skipping the rest of this game\n";
        return true;
    }

    return false;
}

} // namespace

std::string analyse_game(ChessGame &chess_game, const std::filesystem::path &chess_engine, const UciOptions &opts) {
    UciEngine engine(chess_engine, opts.hash_size_mb, opts.threads);

    // a game can start from a custom position (SetUp/FEN tags), possibly with black to move first
    std::string start_position = "startpos";
    for (const auto &[tag, value] : chess_game.tags) {
        if (tag == "FEN") {
            start_position = "fen " + value;

            std::istringstream fen_fields(value);
            std::string piece_placement, side_to_move;
            fen_fields >> piece_placement >> side_to_move;
            chess_game.first_player = (side_to_move == "b") ? 1 : 0;
        }
    }

    // the moves played so far are appended to this command and sent before each search
    std::string position = "position " + start_position + " moves";
    position.reserve(position.size() + chess_game.moves.size() * 6);
    engine.set_position(position);

    std::cout << "analysing current game...\n";
    // a steady clock: in libstdc++ high_resolution_clock is the wall clock, which can jump during a long analysis
    const auto start = std::chrono::steady_clock::now();

    // the last element of `moves` is the game result; std::ssize keeps the count signed, so an empty list cannot
    // wrap around to a huge size
    const auto move_count = std::ssize(chess_game.moves) - 1;

    // start_on_move and until_move are move numbers (start_on_move 0 and 1 both mean "from the first move"), and
    // each move is two plies
    const int first_analysed_ply = std::max(0, opts.start_on_move - 1) * 2;

    for (int i = 0; i < move_count && i < opts.until_move * 2; i++) {
        std::cout << "\r" << static_cast<float>(i) / static_cast<float>(move_count) * 100.f << "%...";

        const int player         = (i + chess_game.first_player) % 2; // 0 = white, 1 = black
        const auto moving_side   = static_cast<Side>(player);
        const bool white_to_move = moving_side == Side::White;
        const auto move          = to_uci_move(chess_game.moves[i]);

        const bool analysed = i >= first_analysed_ply &&
                              (opts.player_filter == Side::Both || opts.player_filter == moving_side);

        if (analysed) {
            const auto best   = engine.search(opts.depth);
            const auto played = (move == best.best_move) ? best.score : engine.search(opts.depth, move).score;

            const auto assessed = assessment::assess_move(played.centipawns - best.score.centipawns,
                played.centipawns, played.mate_in_moves, best.score.mate_in_moves);

            DEBUG_LOG("move " + move + ": " + std::to_string(played.centipawns) + " cp / mate " +
                      std::to_string(played.mate_in_moves) + ", best " + best.best_move + ": " +
                      std::to_string(best.score.centipawns) + " cp / mate " +
                      std::to_string(best.score.mate_in_moves));

            chess_game.label_counts.at(player)[assessed.label]++;
            chess_game.player_move_centipawn[i] = played.centipawns;
            chess_game.best_move_centipawn[i]   = best.score.centipawns;

            // --min-loss: a move that is less than `min_loss_cp` centipawns worse than the engine's best move is
            // left unannotated. a move involving a forced mate is always annotated, because a centipawn loss is
            // not meaningful for it. the statistics count the move either way.
            const bool mate_involved = (played.mate_in_moves != 0) || (best.score.mate_in_moves != 0);
            const int centipawn_loss = best.score.centipawns - played.centipawns;

            if (opts.min_loss_cp <= 0 || mate_involved || centipawn_loss >= opts.min_loss_cp) {
                const MoveAnalysis analysis{move, played, best, assessed, white_to_move};
                chess_game.annotations[i] = annotate_move(analysis, opts.move_symbols, opts.eval_format);
            }

            // --stop-at-score: the game is decided, stop analysing the rest of it. the remaining moves stay in the
            // output without an annotation, and the next game in the file is analysed as usual.
            const int move_number = (i + chess_game.first_player) / 2 + 1;

            if (opts.stop_at_score_cp > 0 &&
                game_is_decided(played, opts.stop_at_score_cp, white_to_move, move_number)) {
                break;
            }
        }

        position += " " + move;
        engine.set_position(position);
    }

    const auto end = std::chrono::steady_clock::now();
    std::cout << "\nanalysis done, stopping " << chess_engine.string() << "...\n";
    std::cout << "analysis took " << std::chrono::duration_cast<std::chrono::seconds>(end - start).count()
              << " sec(s)\n";

    engine.quit();

    std::cout << "adding comments...\n";
    auto analysed = analysed_pgn(chess_game);
    std::cout << "analysis of current game done!\n\n";

    return analysed;
}
