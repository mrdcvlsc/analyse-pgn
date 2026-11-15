#include "uci_engine.hpp"

#include "../utils/logger.hpp"

#include <boost/asio/buffer.hpp>
#include <boost/asio/read_until.hpp>
#include <boost/asio/write.hpp>
#include <boost/process/v2/stdio.hpp>

#include <charconv>
#include <chrono>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace {

// the most lines apgn reads while waiting for one answer from the engine, before it gives up on the engine
const int MAX_UNEXPECTED_LINES = 100'000;

// the move after "bestmove" in a uci `bestmove <move> [ponder <move>]` line. moves are 4 characters long, or 5 for
// promotions (e.g. "e7e8q"), so they must not be cut to a fixed length.
std::string parse_bestmove(const std::string &bestmove_line) {
    std::istringstream words(bestmove_line);
    std::string word;

    while (words >> word) {
        if (word == "bestmove" && words >> word) {
            return word;
        }
    }

    return "";
}

// the score in a uci "info ... score cp <n> ..." or "info ... score mate <n> ..." line. std::from_chars reports
// malformed text, which std::atoi would have turned into 0, a level score.
SearchScore parse_score(const std::string &info_line) {
    SearchScore score;
    std::istringstream words(info_line);
    std::string word;

    while (words >> word) {
        if (word != "cp" && word != "mate") {
            continue;
        }

        std::string value;
        words >> value;

        int number            = 0;
        const auto *value_end = value.data() + value.size();
        const auto [end, ec]  = std::from_chars(value.data(), value_end, number);

        if (ec != std::errc{} || end != value_end) {
            throw std::runtime_error("unexpected score in the chess engine's output: " + info_line);
        }

        (word == "cp" ? score.centipawns : score.mate_in_moves) = number;
        break;
    }

    return score;
}

// the moves of the principal variation after `best_move`, in an "info ... pv e2e4 e7e5 g1f3" line
std::string continuation_after(const std::string &info_line, const std::string &best_move) {
    const auto pv = info_line.find(" pv "); // with the spaces: "multipv 1" must not match
    if (pv == std::string::npos || best_move.empty()) {
        return "";
    }

    const auto best_move_index = info_line.find(best_move, pv);
    if (best_move_index == std::string::npos) {
        return "";
    }

    auto continuation = info_line.substr(best_move_index + best_move.size());
    if (!continuation.empty() && continuation.front() == ' ') {
        continuation.erase(0, 1);
    }

    return continuation;
}

} // namespace

UciEngine::UciEngine(const std::filesystem::path &executable, int hash_size_mb, int threads)
    : executable_(executable), stdout_(ctx_), stdin_(ctx_),
      process_(ctx_.get_executor(), to_process_path(executable), {}, process::process_stdio{stdin_, stdout_, {}}) {

    // an engine may print a banner when it starts (stockfish does) or print nothing until its first command (uci
    // does not require a banner), so apgn does not wait for one: any banner is skipped by the wait for "uciok"
    std::cout << "running " << executable_.string() << "...\n";

    send("uci\n", "failed to send 'uci' to engine: ");

    for (int lines = 0; read_line("error while waiting for uciok: ") != "uciok"; lines++) {
        if (lines > MAX_UNEXPECTED_LINES) {
            throw std::runtime_error("the chess engine never answered 'uci' with 'uciok'");
        }
    }

    std::cout << "setting uci options...\n";

    const std::string options[] = {
        "setoption name Ponder value false",
        "setoption name Hash value " + std::to_string(hash_size_mb),
        "setoption name Threads value " + std::to_string(threads),
    };

    for (const auto &option : options) {
        send(option + "\n", "error on '" + option + "': ");
    }

    send("isready\n", "unable to send isready: ");
    read_line("error on uci 'isready', unable to receive 'readyok': ");

    send("ucinewgame\n", "unable to start a new game: ");

    std::cout << "initial setups complete\n";
}

void UciEngine::set_position(const std::string &position_command) {
    send(position_command + "\n", "error sending the position to the engine: ");
}

SearchResult UciEngine::search(int depth, const std::string &search_move) {
    std::string go_command = "go depth " + std::to_string(depth);
    if (!search_move.empty()) {
        go_command += " searchmoves " + search_move;
    }

    send(go_command + "\n", "error starting analysis: ");

    // the last "info ... score ..." line is the result of the deepest search. other lines (e.g. "info string ...",
    // "info ... currmove ...") can come between it and "bestmove", and only a line that starts with "bestmove"
    // ends the search: an info string may mention the word too.
    std::string score_line;

    for (int lines = 0; lines <= MAX_UNEXPECTED_LINES; lines++) {
        const auto line = read_line("error reading analysis output: ");

        if (line.rfind("info", 0) == 0 && line.find(" score ") != std::string::npos) {
            score_line = line;
        }

        if (line.rfind("bestmove", 0) == 0) {
            SearchResult result;
            result.best_move    = parse_bestmove(line);
            result.continuation = continuation_after(score_line, result.best_move);
            result.score        = parse_score(score_line);
            return result;
        }
    }

    throw std::runtime_error("the chess engine never answered '" + go_command + "' with 'bestmove'");
}

int UciEngine::quit() {
    send("quit\n", "unable to properly close chess engine with 'quit': ");

    // let the engine exit by itself after "quit" (closing its stdin too): killing it right away made it report
    // exit status 15 (SIGTERM). it is only stopped forcefully if it is still running after a few seconds.
    stdin_.close();

    bool exited = false;
    int status  = 0;

    process_.async_wait([&](error_code wait_ec, int exit_code) {
        exited = true;
        status = wait_ec ? -1 : exit_code;
    });

    ctx_.restart();
    ctx_.run_for(std::chrono::seconds(5));

    if (!exited) {
        std::cout << "warning: " << executable_.string() << " did not exit after 'quit', stopping it\n";
        error_code terminate_ec;
        process_.terminate(terminate_ec);
        ctx_.run(); // completes the pending wait
    }

    if (status) {
        std::cout << "uci chess engine return status : " << status << '\n';
        std::cout << "warning: an error might have occurred\n";
    } else {
        std::cout << "uci engine return status : " << status << " <- no errors : success\n";
    }

    return status;
}

void UciEngine::send(const std::string &command, const std::string &what_failed) {
    DEBUG_LOG(">>> send: " + command);

    error_code ec;
    asio::write(stdin_, asio::buffer(command), ec);
    check_for_error(what_failed, process_, ec);
}

std::string UciEngine::read_line(const std::string &what_failed) {
    error_code ec;
    asio::read_until(stdout_, stdout_buffer_, '\n', ec);
    check_for_error(what_failed, process_, ec);

    auto line = readline_child_stdout(stdout_buffer_);
    DEBUG_LOG("engine: " + line);

    return line;
}
