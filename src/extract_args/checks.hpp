#pragma once

#include <cstddef>
#include <string>

bool is_number(const std::string &input);

// true for a value given in pawns: digits, optionally followed by '.' and one or two digits
bool is_pawn_number(const std::string &input);

// throws std::invalid_argument when the flag at `index` is the last argument, so it has no value
void require_flag_value(int index, std::size_t arg_cnt, const std::string &argument);

// throws std::invalid_argument for a flag value that is not valid, e.g. "invalid depth value 'abc' given in the
// flag --depth". argument errors are thrown, like every other error, and reported by main().
[[noreturn]] void throw_invalid_value(const std::string &what, const std::string &param_flag, const std::string &value);