#pragma once

#include <cstdint>
#include <string>
#include <utility>

namespace comments {
namespace winning {
const std::pair<std::uint8_t, std::string> BRILLIANT = {1, "brilliant !!!"};
const std::pair<std::uint8_t, std::string> EXCELLENT = {2, "excellent !!"};
const std::pair<std::uint8_t, std::string> GOOD      = {3, "good !"};
const std::pair<std::uint8_t, std::string> MISSED    = {4, "missed !??"};
} // namespace winning

namespace losing {
const std::pair<std::uint8_t, std::string> ACCURATE_3   = {5, "accurate !!!"};
const std::pair<std::uint8_t, std::string> ACCURATE_2   = {6, "accurate !!"};
const std::pair<std::uint8_t, std::string> QUESTIONABLE = {7, "questionable ?"};
const std::pair<std::uint8_t, std::string> INACCURATE   = {8, "inaccurate ?"};
const std::pair<std::uint8_t, std::string> MISTAKE_2    = {9, "mistake ??"};
const std::pair<std::uint8_t, std::string> MISTAKE_3    = {10, "mistake ???"};
const std::pair<std::uint8_t, std::string> BLUNDER      = {11, "blunder !??"};
} // namespace losing

std::pair<std::uint8_t, std::string> rank(const std::string &comment);

// the standard NAG for a move-quality label, or "" for a label that is not worth a glyph.
std::string move_nag(const std::string &label);

// the standard NAG for a position status, converted to white's point of view.
std::string position_nag(const std::string &status, bool white_to_move);
} // namespace comments

// cp_pmvbmv_dif: the played move's centipawns minus the best move's; cp_pmv: the played move's centipawns;
// cm_pmv / cm_bmv: the played / best move's forced mate in N moves (0 when there is none)
std::string score_comments(int cp_pmvbmv_dif, int cp_pmv, int cm_pmv, int cm_bmv);