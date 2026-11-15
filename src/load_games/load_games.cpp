#include "../load_games/load_games.hpp"
#include "../utils/get_exe_dir.hpp"
#include "../utils/logger.hpp"
#include "../utils/process_utils.hpp"

#include <boost/asio/buffer.hpp>
#include <boost/asio/error.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/readable_pipe.hpp>
#include <boost/process.hpp>
#include <boost/process/v2/process.hpp>
#include <boost/process/v2/stdio.hpp>
#include <boost/system/detail/error_code.hpp>

#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

// shows pgn-extract's diagnostics (they were written to `log_path` instead of the console), deletes the file, and
// returns how many games pgn-extract read: its summary line is "N game(s) matched out of M." and M is the count
static std::size_t show_diagnostics(const std::filesystem::path &log_path) {
    std::size_t games_in_file = 0;

    {
        std::ifstream log_file(log_path);
        std::string line;

        while (std::getline(log_file, line)) {
            std::cerr << line << '\n';

            std::istringstream words(line);
            std::size_t matched = 0, processed = 0;
            std::string game_word, matched_word, out_word, of_word;

            if (words >> matched >> game_word >> matched_word >> out_word >> of_word >> processed &&
                matched_word == "matched" && out_word == "out" && of_word == "of") {
                games_in_file = processed;
            }
        }
    }

    std::error_code remove_ec;
    std::filesystem::remove(log_path, remove_ec);

    return games_in_file;
}

LoadedGames load_games(const std::string &filename) {
    std::cout << "reading pgn file : " << filename << '\n';

    namespace asio    = boost::asio;
    namespace process = boost::process;
    namespace fs      = std::filesystem;

    asio::io_context ctx;
    asio::readable_pipe pipe_stdout{ctx};

    auto pgn_extract = (fs::path(get_exe_dir()) / "bin" / "pgn-extract" /
#if defined(_WIN32)
                        "pgn-extract.exe"
#else
                        "pgn-extract"
#endif
        )
                           .string();

    std::cout << "converting '" + filename + "' file to long-algebraic notation...\n";

    // pgn-extract leaves out a game it cannot read (an illegal move in it) and still exits with 0. its diagnostics
    // go to a file so apgn can count those games; boost opens the file itself, so its path is not limited to the
    // characters of a narrow code page.
    const auto log_path =
        fs::temp_directory_path() / ("apgn-pgn-extract-" + std::to_string(std::random_device{}()) + ".log");

    auto child_process = process::process(ctx.get_executor(), pgn_extract,
        // only the moves of the game itself: an annotated game's comments, NAGs and variations (apgn's own
        // output has all three) would otherwise be read as moves
        {"-Wlalg", "--nocomments", "--nonags", "--novars", "--nomovenumbers", "--nochecks", filename},
        process::process_stdio{{}, pipe_stdout, to_process_path(log_path)});

    std::string std_output;
    boost::system::error_code ec;

    asio::read(pipe_stdout, asio::dynamic_buffer(std_output), ec);

    int exit_code = child_process.wait();
    const auto games_in_file = show_diagnostics(log_path);

    if (exit_code) {
        throw std::runtime_error("pgn-extract returned exit code " + std::to_string(exit_code) +
                                 " in 'load_games' function, possible error occured, apgn program discontinued");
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

    std::vector<ChessGame> games;
    ChessGame curr_game;

    std::istringstream process_output(std_output);
    std::string line;

    bool in_headers = false, in_moves = false;
    auto npos = std::string::npos;

    while (std::getline(process_output, line)) {
        if (line.empty()) {
            continue;
        }

        if (line.front() == '[' && !in_headers && !in_moves) {
            curr_game  = ChessGame();
            in_headers = true;
        }

        if (in_headers && line.front() == '[') {
            auto tag_end   = line.find(' ');
            auto val_start = line.find('"');
            auto val_end   = line.rfind('"');

            if (tag_end != npos && val_start != npos && val_end != npos && val_end > val_start) {
                std::string tag = line.substr(1, tag_end - 1);
                std::string val = line.substr(val_start + 1, val_end - val_start - 1);
                curr_game.tags.push_back(std::make_pair(tag, val));
            }

            continue;
        }

        if (in_headers && !in_moves && line.front() != '[') {
            in_headers = false;
            in_moves   = true;
        }

        if (in_moves) {
            std::istringstream line_of_moves(line);
            std::string move;

            while (line_of_moves >> move) {
                if (move.find('.') != npos) {
                    continue;
                }

                curr_game.moves.push_back(move);

                if (move == "1-0" || move == "0-1" || move == "1/2-1/2" || move == "*") {
                    in_headers = in_moves = false;
                    games.push_back(curr_game);
                    curr_game = ChessGame();
                    break;
                }
            }
        }
    }

    std::cout << filename << " game loaded to program successfully!\n";

    // a game pgn-extract left out, or one without a result that the loop above could not complete
    LoadedGames loaded{games, 0};
    if (games_in_file > games.size()) {
        loaded.unread_games = games_in_file - games.size();

        std::cerr << "warning: could not read " << loaded.unread_games << " of the " << games_in_file
                  << " games in " << filename << " (see the messages above), they are not analysed\n";
    }

    return loaded;
}
