#pragma once

#include "extract_args.hpp"

#include <filesystem>
#include <utility>

// the default chess engine and the default analysis options
std::pair<std::filesystem::path, UciOptions> get_defaults();