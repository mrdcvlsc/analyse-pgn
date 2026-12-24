#pragma once

#include <filesystem>
#include <iostream>
#include <string>

// the time as "2025-01-31+13:45:59", for DEBUG_LOG
std::string get_timestamp();

// DEBUG_LOG prints a message with the time and the place in the code, in debug builds only. a release build still
// compiles the message (without running it), so that both kinds of builds accept the same code.
#ifndef NDEBUG
#define DEBUG_LOG(x)                                                                                                    \
    do {                                                                                                                \
        std::cout << get_timestamp() << "[" << std::filesystem::path(__FILE__).filename().string() << ':' << __LINE__   \
                  << "]: " << (x) << '\n';                                                                              \
    } while (0)
#else
#define DEBUG_LOG(x)                                                                                                    \
    do {                                                                                                                \
        if (false) {                                                                                                    \
            std::cout << (x);                                                                                           \
        }                                                                                                               \
    } while (0)
#endif
