#include "../load_games/load_games.hpp"
#include "../utils/get_exe_dir.hpp"
#include "../utils/logger.hpp"
#include "../utils/process_utils.hpp"
#include "parse_games.hpp"

#include <boost/asio/buffer.hpp>
#include <boost/asio/error.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/readable_pipe.hpp>
#include <boost/process.hpp>
#include <boost/process/v2/process.hpp>
#include <boost/process/v2/stdio.hpp>
#include <boost/system/error_code.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

// shows pgn-extract's messages (they were written to `log_path` instead of the console), deletes the file, and
// returns what they say about the games
static ExtractReport show_messages(const std::filesystem::path &log_path) {
    std::vector<std::string> message_lines;

    {
        std::ifstream log_file(log_path);
        std::string line;

        while (std::getline(log_file, line)) {
            std::cerr << line << '\n';
            message_lines.push_back(line);
        }
    }

    std::error_code remove_ec;
    std::filesystem::remove(log_path, remove_ec);

    return parse_report(message_lines);
}

LoadedGames load_games(const std::filesystem::path &pgn_file) {
    const auto filename = pgn_file.string();
    std::cout << "reading pgn file : " << filename << '\n';

    namespace asio    = boost::asio;
    namespace process = boost::process;
    namespace fs      = std::filesystem;

    asio::io_context ctx;
    asio::readable_pipe pipe_stdout{ctx};

    const auto pgn_extract = to_process_path(pgn_extract_path());

    std::cout << "converting '" + filename + "' file to long-algebraic notation...\n";

    // pgn-extract leaves out a game it cannot read (an illegal move in it) and still exits with 0. its diagnostics
    // go to a file so apgn can count those games; boost opens the file itself, so its path is not limited to the
    // characters of a narrow code page.
    const auto log_path =
        fs::temp_directory_path() / ("apgn-pgn-extract-" + std::to_string(std::random_device{}()) + ".log");

    // pgn-extract gets no standard input, so it can never wait for apgn's own
    auto child_process = process::process(ctx.get_executor(), pgn_extract,
        // only the moves of the game itself: an annotated game's comments, NAGs and variations (apgn's own
        // output has all three) would otherwise be read as moves
        {"-Wlalg", "--nocomments", "--nonags", "--novars", "--nomovenumbers", "--nochecks",
            to_file_argument(pgn_file)},
        process::process_stdio{nullptr, pipe_stdout, to_process_path(log_path)});

    std::string std_output;
    boost::system::error_code ec;

    asio::read(pipe_stdout, asio::dynamic_buffer(std_output), ec);

    int exit_code = child_process.wait();
    const auto report = show_messages(log_path);

    if (exit_code) {
        throw std::runtime_error("pgn-extract returned exit code " + std::to_string(exit_code) +
                                 " while reading '" + filename + "', the games in it could not be loaded");
    }

    std::cout << "conversion of '" + filename + "' file to long-algebraic notation done!\n";

    if (ec && ec != asio::error::eof && ec != asio::error::broken_pipe) {
        // end-of-file and broken pipe are normal here since the program ends after
        // reading every standard output from the child process.
        check_for_error("unable to run pgn-extract: ", child_process, ec);
    }

    DEBUG_LOG("PGN FILE:\n");
    DEBUG_LOG(std_output + '\n');
    DEBUG_LOG("-----eof-----\n");

    std::istringstream process_output(std_output);
    LoadedGames loaded{parse_games(process_output)};
    remove_games_without_result(loaded.games, report);

    std::cout << filename << " game loaded to program successfully!\n";

    // the games pgn-extract left out (an illegal move), and the ones without a result
    if (report.games_in_file > loaded.games.size()) {
        loaded.unread_games = report.games_in_file - loaded.games.size();

        std::cerr << "warning: could not read " << loaded.unread_games << " of the " << report.games_in_file
                  << " games in " << filename
                  << " (see the messages above; a game needs a result such as 1-0), they are not analysed\n";
    }

    return loaded;
}
