#pragma once

#include <string>
#include <utility>
#include <vector>

// a game read from a pgn file
struct ChessGame {
    std::vector<std::pair<std::string, std::string>> tags; // names and values, as they are written in the file
    std::vector<std::string> moves;                        // long algebraic notation: "e2e4", or "b7a8Q" (promotion)
    std::string result;                                    // 1-0, 0-1, 1/2-1/2 or *
};
