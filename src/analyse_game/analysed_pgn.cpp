#include "analysed_pgn.hpp"

#include <iterator>

std::string analysed_pgn(const ChessGame &chess_game) {
    std::string text;
    text.reserve(chess_game.moves.size() * 5 + chess_game.tags.size() * 15 + chess_game.annotations.size() * 30);

    for (const auto &[key, value] : chess_game.tags) {
        text += "[ " + key + " \"" + value + "\" ]\n";
    }

    text.push_back('\n');

    // the last element of `moves` is the game result ("1-0", "*", ...); only the moves before it can be annotated.
    // a move without an annotation (e.g. skipped by --analyse-start-on-move) still needs a separator.
    for (int i = 0; i < std::ssize(chess_game.moves); i++) {
        text.append(chess_game.moves[i]);

        const auto annotation = chess_game.annotations.find(i);
        if (annotation != chess_game.annotations.end()) {
            text.append(annotation->second);
        } else {
            text.push_back(' ');
        }
    }

    text.push_back('\n');
    return text;
}
