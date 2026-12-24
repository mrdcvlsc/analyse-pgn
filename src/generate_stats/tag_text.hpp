#pragma once

#include <string>

// the text of a pgn tag value, for the statistics file: its \" and \\ mean " and \, and JSON text is UTF-8, so a value
// that is not (older pgn files are Latin-1) is converted
std::string tag_text(const std::string &pgn_value);
