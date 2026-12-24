#include "analysed_pgn.hpp"

#include <cstddef>

std::string analysed_pgn(const ChessGame &game, const GameAnalysis &analysis) {
    std::string text;

    for (const auto &[tag, value] : game.tags) {
        text += "[ " + tag + " \"" + value + "\" ]\n";
    }

    text += '\n';

    for (std::size_t ply = 0; ply < game.moves.size(); ply++) {
        // a move without an annotation (e.g. skipped by --analyse-start-on-move) still needs a separator
        const auto &annotation = analysis.annotations.at(ply);
        text += game.moves[ply] + (annotation.empty() ? " " : annotation);
    }

    return text + game.result + '\n';
}
