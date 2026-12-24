#pragma once

#include "../chess_games.hpp"

#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

// the games in pgn-extract's long algebraic output (-Wlalg): tag lines, a blank line, the moves and the result of each
// game. a game that has no result (1-0, 0-1, 1/2-1/2 or *) is left out.
std::vector<ChessGame> parse_games(std::istream &pgn);

// what pgn-extract's messages say about the games in a file
struct ExtractReport {
    std::size_t games_in_file = 0; // every game in the file, also those pgn-extract left out of its output

    // the games whose result is missing, each as pgn-extract describes it ("White - Black Event Site Date").
    // pgn-extract drops the moves of such a game and writes only its tags, or nothing when it is the last one.
    std::vector<std::string> games_without_result;
};

ExtractReport parse_report(const std::vector<std::string> &message_lines);

// removes what pgn-extract wrote for the games without a result: tags without the moves they had
void remove_games_without_result(std::vector<ChessGame> &games, const ExtractReport &report);
