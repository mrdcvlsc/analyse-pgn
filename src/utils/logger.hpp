#pragma once

#include <string>

// prints a message with the time and the place in the code. it can hold text from a pgn file or from the engine,
// so it is shown without control characters.
void debug_log(const char *source_file, int source_line, const std::string &message);

// DEBUG_LOG calls debug_log in debug builds only. a release build still compiles the message (without running it),
// so that both kinds of builds accept the same code.
#ifndef NDEBUG
#define DEBUG_LOG(message) debug_log(__FILE__, __LINE__, message)
#else
#define DEBUG_LOG(message)                                                                                        \
    do {                                                                                                          \
        if (false) {                                                                                              \
            debug_log(__FILE__, __LINE__, message);                                                               \
        }                                                                                                         \
    } while (0)
#endif
