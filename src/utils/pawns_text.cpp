#include "pawns_text.hpp"

#include <cstdlib>

std::string pawns_text(int centipawns, bool plus_sign) {
    const auto absolute  = std::abs(centipawns);
    const auto whole     = absolute / 100;
    const auto remainder = absolute % 100;
    const auto sign      = (centipawns < 0) ? "-" : (plus_sign ? "+" : "");

    return sign + std::to_string(whole) + "." + ((remainder < 10) ? "0" : "") + std::to_string(remainder);
}
