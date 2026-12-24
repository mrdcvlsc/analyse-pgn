#include "load_games.hpp"

#include "../utils/install_paths.hpp"
#include "../utils/logger.hpp"
#include "../utils/messages.hpp"
#include "../utils/pgn_extract_log.hpp"
#include "../utils/process_utils.hpp"
#include "parse_games.hpp"

#include <boost/asio/buffer.hpp>
#include <boost/asio/error.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/readable_pipe.hpp>
#include <boost/process/v2/process.hpp>
#include <boost/process/v2/stdio.hpp>

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

LoadedGames load_games(const std::filesystem::path &pgn_file) {
    const auto shown_name = printable(pgn_file);
    std::cout << "converting '" << shown_name << "' to long algebraic notation...\n";

    // pgn-extract leaves out a game it cannot read (an illegal move in it) and still exits with 0. its messages go
    // to a file so apgn can count those games; boost opens the file itself, so its path is not limited to the
    // characters of a narrow code page.
    const PgnExtractLog log;

    asio::io_context ctx;
    asio::readable_pipe pipe_stdout{ctx};

    // pgn-extract gets no standard input, so it can never wait for apgn's own
    process::process pgn_extract(ctx.get_executor(), to_process_path(pgn_extract_path()),
        // only the moves of the game itself: an annotated game's comments, NAGs and variations (apgn's own
        // output has all three) would otherwise be read as moves
        {"-Wlalg", "--nocomments", "--nonags", "--novars", "--nomovenumbers", "--nochecks",
            to_file_argument(pgn_file)},
        process::process_stdio{nullptr, pipe_stdout, to_process_path(log.path())});

    std::string pgn_text;
    error_code ec;
    asio::read(pipe_stdout, asio::dynamic_buffer(pgn_text), ec);

    const int exit_code = pgn_extract.wait();
    const auto report   = parse_report(log.show());

    if (exit_code) {
        throw std::runtime_error("pgn-extract returned exit code " + std::to_string(exit_code) +
                                 " while reading '" + shown_name + "', the games in it could not be loaded");
    }

    // end-of-file (a broken pipe on windows) is how reading everything pgn-extract writes ends
    if (ec && ec != asio::error::eof && ec != asio::error::broken_pipe) {
        throw std::runtime_error("unable to read the output of pgn-extract: " + ec.message());
    }

    DEBUG_LOG("PGN FILE:\n" + pgn_text + "\n-----eof-----\n");

    std::istringstream pgn(pgn_text);
    LoadedGames loaded{parse_games(pgn)};
    remove_games_without_result(loaded.games, report);

    // the games pgn-extract left out (an illegal move), and the ones without a result
    if (report.games_in_file > loaded.games.size()) {
        loaded.unread_game_count = report.games_in_file - loaded.games.size();

        warn("could not read " + std::to_string(loaded.unread_game_count) + " of the " +
             std::to_string(report.games_in_file) + " games in " + shown_name +
             " (see the messages above; a game needs a result such as 1-0), they are not analysed");
    }

    return loaded;
}
