#include "analyse_files/analyse_files.hpp"
#include "extract_args/extract_args.hpp"
#include "info/display_info.hpp"
#include "utils/process_utils.hpp"

#include <csignal>
#include <cstring>
#include <exception>
#include <iomanip>
#include <iostream>

static int run_apgn(int arg_count, char *args[]) {

#ifdef SIGPIPE
    // writing to a chess engine that has exited must fail with an error we can report, not kill apgn
    std::signal(SIGPIPE, SIG_IGN);
#endif

    if (arg_count <= 1) {
        print_info();
        return 0;
    }

    for (int i = 1; i < arg_count; i++) {
        if (std::strcmp(args[i], "--help") == 0) {
            print_help();
            return 0;
        } else if (std::strcmp(args[i], "--version") == 0) {
            print_version();
            return 0;
        }
    }

    const auto arguments = extract_args(arg_count, args);

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "analyse pgn (apgn) program starting...\n";

    return analyse_files(arguments) ? 0 : 1;
}

int main(int argc, char *argv[]) {
    try {
        open_missing_standard_handles();
        return run_apgn(argc, argv);
    } catch (const std::exception &error) {
        // report failures (bad arguments, missing files, engine errors) instead of aborting
        std::cerr << "\nerror: " << error.what() << '\n';
        return 1;
    }
}
