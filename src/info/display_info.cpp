#include "display_info.hpp"

#include "../extract_args/extract_args.hpp"
#include "../extract_args/flags.hpp"

#include <cstddef>
#include <iostream>
#include <string>

void print_info() {
    std::cout << "\n\tA simple CLI chess game PGN-file analyser.\n"
                 "\tGPL-3.0 License\n"
                 "\thttps://github.com/mrdcvlsc/analyse-pgn\n"
                 "\tuse the command below for more information about this program:\n\n"
                 "\t\tapgn --help\n\n";
}

void print_help() {
    std::cout << "Help menu       : apgn --help\n"
                 "Display version : apgn --version\n\n"
                 "Flags:\n\n";

    const auto defaults = default_arguments();

    for (const auto &flag : all_flags()) {
        const auto heading = flag.name + " " + flag.value_hint + " - ";
        std::cout << heading;

        for (std::size_t i = 0; i < flag.description.size(); i++) {
            std::cout << (i == 0 ? "" : std::string(heading.size(), ' ')) << flag.description[i] << '\n';
        }

        if (!flag.allowed_values.empty()) {
            std::cout << "        allowed: " << flag.allowed_values << '\n';
        }

        std::cout << "        default: ";
        if (flag.default_depends_on_system) {
            std::cout << flag.default_note;
        } else {
            std::cout << flag.value_text(defaults)
                      << (flag.default_note.empty() ? "" : " (" + flag.default_note + ")");
        }
        std::cout << "\n\n";
    }

    std::cout << "Examples:\n\n"
                 "    apgn myGame1.pgn myGame2.pgn\n\n"
                 "    apgn --player black --threads 4 myGame1.pgn myGame2.pgn\n\n"
                 "    apgn --engine C:/User/Downloads/Stockfish8.exe --depth 25 myGame1.pgn\n\n"
                 "    NOTE: the default value is used for every flag that is not given.\n";
}

void print_version() {
    const int pointer_bits = sizeof(void *) * 8;
    std::cout << "apgn " << pointer_bits << "-bit : version " << APGN_VERSION << "\n";
}
