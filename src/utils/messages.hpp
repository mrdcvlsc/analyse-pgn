#pragma once

#include <filesystem>
#include <string>

// `text` with every control character replaced by '?'. text from a file (the tags of a game) or a file name can
// hold sequences that a terminal would act on, such as moving the cursor over earlier output.
std::string printable(const std::string &text);

// the same for text of several lines, which keeps its line breaks
std::string printable_lines(const std::string &text);

// the name of a file as apgn shows it
std::string printable(const std::filesystem::path &path);

// prints "warning: <message>" to standard error
void warn(const std::string &message);
