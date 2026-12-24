#if defined(_WIN32) || defined(_WIN64)
#define WIN32_LEAN_AND_MEAN
#endif

#include "analyse_game/analyse_game.hpp"
#include "extract_args/extract_args.hpp"
#include "generate_stats/generate_stats.hpp"
#include "info/display_info.hpp"
#include "load_games/load_games.hpp"
#include "save_games/save_games.hpp"
#include "utils/get_exe_dir.hpp"
#include "utils/logger.hpp"
#include "utils/messages.hpp"
#include "utils/process_utils.hpp"

#include <csignal>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

// always put this at the end
#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#endif

namespace fs = std::filesystem;

static int run_apgn(int argc, char *argv[]) {

#ifdef SIGPIPE
    // writing to a chess engine that has exited must fail with an error we can report, not kill apgn
    std::signal(SIGPIPE, SIG_IGN);
#endif

    if (argc <= 1) {
        print_info();
        return 0;
    } else if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        print_help();
        return 0;
    } else if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        print_version();
        return 0;
    }

    auto args             = extract_args(argc, argv);
    auto chess_engine_exe = args.first.chess_engine_exe;
    auto chess_pgn_files  = args.first.chess_pgn_files;
    auto options          = args.second;

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "analyse pgn (apgn) program starting...\n\n";

    // what could not be done, over every pgn file: games that could not be read, analysed games pgn-extract
    // could not write, and statistics files that could not be written
    std::size_t unread_games    = 0;
    std::size_t missing_games   = 0;
    std::size_t unwritten_stats = 0;

    // one engine for every game: starting one, and clearing its hash table, takes time
    UciEngine engine(chess_engine_exe, options.hash_size_mb, options.threads);

    for (const auto &pgn_file : chess_pgn_files) {
        std::cout << "loading chess games in " << printable(pgn_file) << " file...\n";
        auto loaded       = load_games(pgn_file);
        auto &chess_games = loaded.games;
        unread_games += loaded.unread_games;

        if (chess_games.empty()) {
            warn("no games found in " + printable(pgn_file) +
                 " (a game needs its moves and a result such as 1-0), skipping it");
            continue;
        }

        std::cout << '\n';

        std::string analysed_games = "";
        for (auto &chess_game : chess_games) {
            analysed_games += analyse_game(chess_game, engine, options) + '\n';
        }

        std::cout << '\n';

        const auto analysed_pgn_file = pgn_file.parent_path() / ("analyzed-" + pgn_file.filename().string());
        missing_games += save_games(analysed_pgn_file, analysed_games, chess_games.size());

        std::cout << '\n';

        auto stats_file = (pgn_file.parent_path() /
                           ("analyzed-stats-" + pgn_file.filename().replace_extension(".json").string()))
                              .string();

        if (!generate_stats(chess_games, stats_file)) {
            unwritten_stats++;
        }
    }

    engine.quit();

    // everything else is still written, but the run did not fully succeed
    bool complete = true;

    if (unread_games) {
        std::cerr << "\nerror: " << unread_games << " game(s) could not be read, see the warnings above\n";
        complete = false;
    }

    if (missing_games) {
        std::cerr << "\nerror: " << missing_games
                  << " analysed game(s) could not be saved, see the warnings above\n";
        complete = false;
    }

    if (unwritten_stats) {
        std::cerr << "\nerror: " << unwritten_stats
                  << " statistics file(s) could not be written, see the warnings above\n";
        complete = false;
    }

    return complete ? 0 : 1;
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