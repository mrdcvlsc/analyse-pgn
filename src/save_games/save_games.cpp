#include "save_games.hpp"

#include "../utils/install_paths.hpp"
#include "../utils/logger.hpp"
#include "../utils/messages.hpp"
#include "../utils/output_file.hpp"
#include "../utils/pgn_extract_log.hpp"
#include "../utils/process_utils.hpp"

#include <boost/asio/buffer.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/writable_pipe.hpp>
#include <boost/asio/write.hpp>
#include <boost/process/v2/process.hpp>
#include <boost/process/v2/stdio.hpp>

#include <fstream>
#include <iostream>
#include <stdexcept>

// the number of games in a pgn file written by pgn-extract, which always gives a game its Event tag
static std::size_t count_games(const std::filesystem::path &pgn_file) {
    std::ifstream file(pgn_file);
    std::string line;
    std::size_t games = 0;

    while (std::getline(file, line)) {
        if (line.rfind("[Event ", 0) == 0) {
            games++;
        }
    }

    return games;
}

std::size_t save_games(
    const std::filesystem::path &output_file, const std::string &long_algebraic_games, std::size_t game_count) {
    const auto shown_name = printable(output_file);
    std::cout << "converting the analysed games to pgn...\n";
    DEBUG_LOG("ANALYSED GAMES: " + long_algebraic_games);

    OutputFile output(output_file);
    const PgnExtractLog log;

    asio::io_context ctx;
    asio::writable_pipe pipe_stdin{ctx};

    // with --output nothing goes to its standard output. it must not inherit apgn's: windows cannot start a program that
    // is given one handle twice, and a program that starts apgn may have used one for both output and errors.
    process::process pgn_extract(ctx.get_executor(), to_process_path(pgn_extract_path()),
        {"-WsanPNBRQK", "--output", to_file_argument(output.temporary_path())},
        process::process_stdio{pipe_stdin, nullptr, to_process_path(log.path())});

    error_code write_ec;
    asio::write(pipe_stdin, asio::buffer(long_algebraic_games), write_ec);

    // closing stdin tells pgn-extract the input is complete, it then finishes writing the file and exits by itself
    error_code close_ec;
    pipe_stdin.close(close_ec);

    // its messages explain a failure (a file it cannot write), so they are shown before any error is thrown
    const int exit_code = pgn_extract.wait();
    log.show();

    if (exit_code || write_ec) {
        throw std::runtime_error("pgn-extract could not write '" + shown_name + "' (exit code " +
                                 std::to_string(exit_code) + (write_ec ? ", " + write_ec.message() : std::string()) +
                                 "), the analysed games were not saved");
    }

    // pgn-extract leaves out a game it cannot read (an illegal move in it) and still exits with 0
    const auto saved_count   = count_games(output.temporary_path());
    const auto missing_count = (saved_count < game_count) ? game_count - saved_count : 0;

    // without a single game the file of an earlier run is better than an empty one
    if (saved_count > 0) {
        output.commit();
    }

    if (missing_count) {
        warn("pgn-extract rejected " + std::to_string(missing_count) + " of the " + std::to_string(game_count) +
             " analysed games (see its messages above), they are missing from " + shown_name);
        std::cout << saved_count << " of " << game_count << " analysed games saved to " << shown_name << '\n';
    } else {
        std::cout << "pgn game saved to " << shown_name << "!\n";
    }

    return missing_count;
}
