#include "extract_args.hpp"

#include "../utils/install_paths.hpp"
#include "../utils/messages.hpp"
#include "flags.hpp"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

namespace {

// the most threads apgn gives the engine by default
const int MAX_DEFAULT_THREADS = 512;

// a pgn file is recognised by its extension (".pgn", any letter case), not by "pgn" appearing anywhere in the path
bool is_pgn_file(const std::string &argument) {
    auto extension = std::filesystem::path(argument).extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    return extension == ".pgn";
}

void print_arguments(const Arguments &arguments) {
    std::cout << "\n================= flag values ================\n\n";

    for (const auto &flag : all_flags()) {
        std::cout << std::left << std::setw(22) << flag.shown_name << " : " << flag.value_text(arguments) << '\n';
    }

    if (arguments.options.depth > 12) {
        std::cout << "\nNOTE: depth is set greater than 12!!!\n"
                     "      analysis might take longer...\n";
    }

    std::cout << "\n============ pgn files to analyse ============\n";

    int number = 1;
    for (const auto &pgn_file : arguments.pgn_files) {
        std::cout << number++ << ".) " << printable(pgn_file) << '\n';
    }

    std::cout << "\n==============================================\n";
}

} // namespace

Arguments default_arguments() {
    // ~75% of the cpu threads, at least 1 (hardware_concurrency() is 0 when unknown)
    const auto cpu_thread_count = std::thread::hardware_concurrency();
    const int thread_count      = static_cast<int>(static_cast<float>(cpu_thread_count) * 0.75f);

    Arguments defaults;
    defaults.chess_engine_exe     = default_engine_path();
    defaults.options.thread_count = std::clamp(thread_count, 1, MAX_DEFAULT_THREADS);
    return defaults;
}

Arguments extract_args(int arg_count, char *args[]) {
    Arguments arguments = default_arguments();

    for (int i = 1; i < arg_count; i++) {
        const std::string argument = args[i];
        const auto &flags          = all_flags();

        const auto flag = std::find_if(flags.begin(), flags.end(),
            [&](const Flag &candidate) { return candidate.name == argument; });

        if (flag != flags.end()) {
            if (i + 1 >= arg_count) {
                throw std::invalid_argument("The given flag '" + argument + "' does not have a value");
            }

            flag->set(arguments, args[++i]);
        } else if (is_pgn_file(argument)) {
            if (!std::filesystem::exists(argument)) {
                throw std::invalid_argument("the pgn file '" + printable(argument) + "' does not exist");
            }

            arguments.pgn_files.emplace_back(argument);
        } else if (argument.rfind('-', 0) == 0) {
            throw std::invalid_argument("unknown flag '" + printable(argument) + "', see apgn --help");
        } else {
            warn("ignoring the unknown parameter '" + printable(argument) + "'");
        }
    }

    const auto &options = arguments.options;
    if (options.start_on_move > options.until_move) {
        throw std::invalid_argument("--analyse-start-on-move " + std::to_string(options.start_on_move) +
                                    " is after --analyse-until-move " + std::to_string(options.until_move) +
                                    ", there would be nothing to analyse");
    }

    if (arguments.pgn_files.empty()) {
        throw std::invalid_argument("no pgn files detected to analyse, early exit");
    }

    print_arguments(arguments);
    return arguments;
}
