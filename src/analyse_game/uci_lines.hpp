#pragma once

#include "search_result.hpp"

#include <optional>
#include <string>

// functions that read single lines of a uci engine's output

// the move in a "bestmove <move> [ponder <move>]" line, or "" when it has none
std::string parse_bestmove(const std::string &line);

// the score in an "info ... score cp <n> ..." or "info ... score mate <n> ..." line. nothing for every other line,
// also for an "info string", whose text can be anything. throws std::runtime_error when the score is not a number.
std::optional<SearchScore> parse_score(const std::string &line);

// the moves after `best_move` in the principal variation of an "info ... pv e2e4 e7e5 g1f3" line
std::string continuation_after(const std::string &line, const std::string &best_move);

// an option the engine lists, e.g. "option name Hash type spin default 16 min 1 max 131072"
struct UciOption {
    std::string name;
    std::optional<int> max;
};

std::optional<UciOption> parse_option(const std::string &line);
