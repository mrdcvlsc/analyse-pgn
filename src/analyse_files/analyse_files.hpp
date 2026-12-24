#pragma once

#include "../extract_args/extract_args.hpp"

// analyses every pgn file and writes the analysed games and their statistics next to it. what can be done is done,
// also after a game or a file fails; returns false when anything is missing, after printing what.
bool analyse_files(const Arguments &arguments);
