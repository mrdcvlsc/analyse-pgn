#include "analyse_files.hpp"

#include "../analyse_game/analysed_pgn.hpp"
#include "../generate_stats/game_stats.hpp"
#include "../load_games/load_games.hpp"
#include "../save_games/save_games.hpp"
#include "../utils/messages.hpp"
#include "../utils/output_file.hpp"
#include "game_analyser.hpp"

#include <cstddef>
#include <exception>
#include <iostream>
#include <string>

namespace {

struct OutputPaths {
    std::filesystem::path pgn;
    std::filesystem::path stats;
};

// "game.pgn" gives "analyzed-game.pgn" and "analyzed-stats-game.json", in the same folder
OutputPaths output_paths(const std::filesystem::path &pgn_file) {
    auto stats_name = pgn_file.filename();
    stats_name.replace_extension(".json");

    return {pgn_file.parent_path() / ("analyzed-" + pgn_file.filename().string()),
        pgn_file.parent_path() / ("analyzed-stats-" + stats_name.string())};
}

// what could not be done, over every pgn file
struct Problems {
    std::size_t unread_game_count     = 0; // games that pgn-extract could not read
    std::size_t failed_game_count     = 0; // games whose analysis failed, or was not tried after giving up
    std::size_t unsaved_game_count    = 0; // analysed games that could not be written
    std::size_t unwritten_stats_count = 0;
    std::size_t failed_file_count     = 0; // files that could not be read, or were not tried after giving up

    // prints a line for every kind of problem, returns whether there was any
    bool report() const {
        const auto line = [](std::size_t count, const std::string &what) {
            if (count > 0) {
                std::cerr << "\nerror: " << count << ' ' << what << ", see the messages above\n";
            }
        };

        line(unread_game_count, "game(s) could not be read");
        line(failed_game_count, "game(s) could not be analysed");
        line(unsaved_game_count, "analysed game(s) could not be saved");
        line(unwritten_stats_count, "statistics file(s) could not be written");
        line(failed_file_count, "pgn file(s) could not be analysed");

        return unread_game_count || failed_game_count || unsaved_game_count || unwritten_stats_count ||
               failed_file_count;
    }
};

void analyse_file(const std::filesystem::path &pgn_file, GameAnalyser &analyser, Problems &problems) {
    std::cout << "\nloading chess games in " << printable(pgn_file) << " file...\n";

    const auto loaded = load_games(pgn_file);
    problems.unread_game_count += loaded.unread_game_count;

    if (loaded.games.empty()) {
        warn("no games found in " + printable(pgn_file) +
             " (a game needs its moves and a result such as 1-0), skipping it");
        return;
    }

    std::string analysed_games;
    FileStats file_stats;

    for (std::size_t i = 0; i < loaded.games.size(); i++) {
        const auto &game     = loaded.games[i];
        const auto game_name = "game " + std::to_string(i + 1) + " of " + std::to_string(loaded.games.size());

        if (!analyser.has_given_up()) {
            std::cout << "\nanalysing " << game_name << "...\n";
        }

        if (const auto analysis = analyser.analyse(game, game_name)) {
            analysed_games += analysed_pgn(game, *analysis) + '\n';
            file_stats.games.push_back(game_stats(game, *analysis));
        } else {
            problems.failed_game_count++;
        }
    }

    // the files of an earlier run are better than empty ones
    if (file_stats.games.empty()) {
        return;
    }

    std::cout << '\n';
    const auto paths      = output_paths(pgn_file);
    const auto game_count = file_stats.games.size();

    try {
        problems.unsaved_game_count += save_games(paths.pgn, analysed_games, game_count);
    } catch (const std::exception &error) {
        std::cerr << "\nerror: " << error.what() << '\n';
        problems.unsaved_game_count += game_count;
    }

    try {
        save_stats(file_stats, paths.stats);
    } catch (const std::exception &error) {
        std::cerr << "\nerror: " << error.what() << '\n';
        problems.unwritten_stats_count++;
    }
}

} // namespace

bool analyse_files(const Arguments &arguments) {
    // before an analysis that can take hours, not after it
    for (const auto &pgn_file : arguments.pgn_files) {
        const auto paths = output_paths(pgn_file);
        require_writable(paths.pgn);
        require_writable(paths.stats);
    }

    GameAnalyser analyser(arguments.chess_engine_exe, arguments.options);
    Problems problems;

    for (const auto &pgn_file : arguments.pgn_files) {
        if (analyser.has_given_up()) {
            std::cerr << "error: " << printable(pgn_file) << " is not analysed\n";
            problems.failed_file_count++;
            continue;
        }

        try {
            analyse_file(pgn_file, analyser, problems);
        } catch (const std::exception &error) {
            std::cerr << "\nerror: " << error.what() << '\n';
            problems.failed_file_count++;
        }
    }

    analyser.finish();
    return !problems.report();
}
