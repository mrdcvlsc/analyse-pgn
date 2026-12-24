#pragma once

#include "arguments.hpp"

#include <functional>
#include <string>
#include <vector>

// a command line flag. the table of flags is the only place that knows a flag: the parser, the list of values apgn
// prints and the --help menu all use it.
struct Flag {
    std::string name;                     // "--depth"
    std::string value_hint;               // what --help shows as its value: "[N]"
    std::vector<std::string> description; // the lines of its --help text
    std::string shown_name;               // its name in the list of values: "hash size"
    std::string allowed_values;           // "1 to 100", or "" when the value hint says it
    std::string default_note;             // what --help says about the default value, or "" for nothing
    bool default_depends_on_system;       // whether --help shows only the note, not the default value itself

    // reads a value into the arguments, throws std::invalid_argument when it is not valid
    std::function<void(Arguments &arguments, const std::string &value)> set;

    // the value that is used, as apgn prints it
    std::function<std::string(const Arguments &arguments)> value_text;
};

const std::vector<Flag> &all_flags();
