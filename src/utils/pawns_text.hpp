#pragma once

#include <string>

// a centipawn score in pawns: "0.25", "-1.30", or with plus_sign "+2.14"
std::string pawns_text(int centipawns, bool plus_sign = false);
