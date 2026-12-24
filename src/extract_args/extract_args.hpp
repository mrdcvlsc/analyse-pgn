#pragma once

#include "arguments.hpp"

// the values that are used for everything that is not given on the command line
Arguments default_arguments();

// reads the command line and prints the values that are used. throws std::invalid_argument when something in it is
// wrong.
Arguments extract_args(int arg_count, char *args[]);
