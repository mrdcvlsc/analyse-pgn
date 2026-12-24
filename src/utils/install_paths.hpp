#pragma once

#include <filesystem>

// the folder apgn's executable is in; apgn looks for its bin folder there. it is kept as a path (wide on windows)
// so that no character of the folder's name is lost to a narrow code page.
std::filesystem::path get_exe_dir();

// <apgn folder>/bin/pgn-extract/pgn-extract[.exe]
std::filesystem::path pgn_extract_path();

// <apgn folder>/bin/engines/stockfish[.exe], the engine used when --engine is not given
std::filesystem::path default_engine_path();
