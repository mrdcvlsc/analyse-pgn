#include "uci_engine.hpp"

#include "../utils/logger.hpp"
#include "../utils/messages.hpp"

#include <boost/asio/buffer.hpp>
#include <boost/asio/error.hpp>
#include <boost/asio/read_until.hpp>
#include <boost/asio/write.hpp>
#include <boost/process/v2/stdio.hpp>

#include <algorithm>
#include <iostream>
#include <istream>
#include <stdexcept>

namespace {

// the most lines apgn reads while waiting for one answer from the engine, before it gives up on the engine
const int MAX_LINES_PER_ANSWER = 100'000;

[[noreturn]] void fail(const std::string &what_failed, const error_code &ec) {
    // end-of-file means the engine closed its output (it exited or crashed). a broken pipe means the same: windows
    // reports a closed pipe that way instead of end-of-file, and writing to an engine that has already exited fails
    // with it on every platform.
    if (ec == asio::error::timed_out) {
        throw std::runtime_error(what_failed + "the chess engine stopped responding");
    } else if (ec == asio::error::eof || ec == asio::error::broken_pipe) {
        throw std::runtime_error(
            what_failed + ec.message() + " (the program stopped responding, it may have exited or crashed)");
    }

    throw std::runtime_error(what_failed + ec.message());
}

} // namespace

UciEngine::UciEngine(const std::filesystem::path &executable, int hash_size_mb, int thread_count,
    std::chrono::milliseconds max_silence)
    : executable_(executable), max_silence_(max_silence), stdout_(ctx_), stdin_(ctx_),
      process_(ctx_.get_executor(), to_process_path(executable), {}, process::process_stdio{stdin_, stdout_, {}}) {

    // an engine may print a banner when it starts (stockfish does) or print nothing until its first command (uci
    // does not require a banner), so apgn does not wait for one: any banner is skipped by the wait for "uciok"
    std::cout << "running " << printable(executable_) << "...\n";

    send("uci", "failed to send 'uci' to engine: ");

    std::string line;
    for (int lines = 0; line != "uciok"; lines++) {
        if (lines > MAX_LINES_PER_ANSWER) {
            throw std::runtime_error("the chess engine never answered 'uci' with 'uciok'");
        }

        line = read_line("error while waiting for uciok: ");

        if (const auto option = parse_option(line)) {
            options_.push_back(*option);
        }
    }

    // stockfish 11 scores a position higher for the player who is to move by default (contempt 24), which would make
    // the scores of the two players disagree
    set_option("Contempt", 0);

    // threads first: a change of the number of threads makes the engine clear its hash table again
    if (!set_option("Threads", thread_count)) {
        std::cout << "the chess engine has no option for the number of threads, --threads is not used\n";
    }

    if (!set_option("Hash", hash_size_mb)) {
        std::cout << "the chess engine has no option for its hash size, --hash-size is not used\n";
    }
}

bool UciEngine::set_option(const std::string &name, int value) {
    const auto option = std::find_if(
        options_.begin(), options_.end(), [&](const UciOption &candidate) { return candidate.name == name; });

    if (option == options_.end()) {
        return false;
    }

    // an engine ignores a value above its maximum, and keeps its default
    if (option->max && value > *option->max) {
        warn("the chess engine allows at most " + std::to_string(*option->max) + " for " + name +
             ", using that instead of " + std::to_string(value));
        value = *option->max;
    }

    send("setoption name " + name + " value " + std::to_string(value), "error setting the option " + name + ": ");
    return true;
}

void UciEngine::new_game() {
    send("ucinewgame", "unable to start a new game: ");

    send("isready", "unable to send isready: ");
    unanswered_isready_++;

    // read_line() counts the answers. a search can leave one behind, see there.
    for (int lines = 0; unanswered_isready_ > 0; lines++) {
        if (lines > MAX_LINES_PER_ANSWER) {
            throw std::runtime_error("the chess engine never answered 'isready' with 'readyok'");
        }

        read_line("error on uci 'isready', unable to receive 'readyok': ");
    }
}

SearchResult UciEngine::search(
    const std::string &position_command, int depth, const std::string &search_move) {
    send(position_command, "error sending the position to the engine: ");

    const auto go_command =
        "go depth " + std::to_string(depth) + (search_move.empty() ? "" : " searchmoves " + search_move);
    send(go_command, "error starting analysis: ");

    // the last score is the result of the deepest search. other lines (e.g. "info string ...", "info ... currmove
    // ...") can come between it and "bestmove".
    std::optional<SearchScore> score;
    std::string score_line;

    for (int lines = 0; lines <= MAX_LINES_PER_ANSWER; lines++) {
        const auto line = read_line("error reading analysis output: ");

        if (const auto line_score = parse_score(line)) {
            score      = line_score;
            score_line = line;
        }

        // only a line that starts with "bestmove" ends the search: an info string may mention the word too
        const auto best_move = parse_bestmove(line);
        if (best_move.empty()) {
            continue;
        }

        if (!score) {
            throw std::runtime_error("the chess engine answered '" + go_command + "' without a score");
        }

        if (!search_move.empty() && best_move != search_move) {
            throw std::runtime_error("the chess engine answered '" + go_command + "' with the move " + best_move +
                                     ": apgn needs an engine that supports 'searchmoves'");
        }

        return {best_move, continuation_after(score_line, best_move), *score};
    }

    throw std::runtime_error("the chess engine never answered '" + go_command + "' with 'bestmove'");
}

void UciEngine::quit() {
    // the engine can be gone already, that is not worth an error any more
    write("quit\n");

    // let the engine exit by itself after "quit" (closing its stdin too): killing it right away made it report
    // exit status 15 (SIGTERM). it is only stopped forcefully if it is still running after a few seconds.
    error_code close_ec;
    stdin_.close(close_ec);

    bool exited = false;
    int status  = 0;

    process_.async_wait([&](const error_code &wait_ec, int exit_code) {
        exited = true;
        status = wait_ec ? -1 : exit_code;
    });

    ctx_.restart();
    ctx_.run_for(std::chrono::seconds(5));

    if (!exited) {
        warn(printable(executable_) + " did not exit after 'quit', stopping it");
        error_code terminate_ec;
        process_.terminate(terminate_ec);
        ctx_.run(); // completes the pending wait
    }

    if (status) {
        warn("the chess engine exited with status " + std::to_string(status) + ", an error might have occurred");
    } else {
        std::cout << "uci engine return status : " << status << " <- no errors : success\n";
    }
}

void UciEngine::send(const std::string &command, const std::string &what_failed) {
    DEBUG_LOG(">>> send: " + command);

    if (const auto ec = write(command + "\n")) {
        fail(what_failed, ec);
    }
}

std::string UciEngine::read_line(const std::string &what_failed) {
    std::optional<error_code> result;
    asio::async_read_until(
        stdout_, stdout_buffer_, '\n', [&](const error_code &ec, std::size_t) { result = ec; });

    if (!completes_in_time(result)) {
        // uci engines answer `isready` at any time, also while they search, so this tells a search that takes long
        // from an engine that hangs. the answer can arrive after the end of the search: new_game() waits for it.
        if (!write("isready\n")) {
            unanswered_isready_++;
        }

        if (!completes_in_time(result)) {
            // the handler above uses this function's variables, so it has to be called before they are gone
            error_code cancel_ec;
            stdout_.cancel(cancel_ec);
            ctx_.restart();
            while (!result && ctx_.run_one()) {
            }

            fail(what_failed, asio::error::timed_out);
        }
    }

    if (*result) {
        fail(what_failed, *result);
    }

    std::istream stream(&stdout_buffer_);
    std::string line;
    std::getline(stream, line);

    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    DEBUG_LOG("engine: " + line);

    if (line == "readyok") {
        unanswered_isready_--;
    }

    return line;
}

// writes `text` to the engine; an engine that does not read its input any more is an error too (timed_out)
error_code UciEngine::write(const std::string &text) {
    std::optional<error_code> result;
    asio::async_write(stdin_, asio::buffer(text), [&](const error_code &ec, std::size_t) { result = ec; });

    if (!completes_in_time(result)) {
        error_code cancel_ec;
        stdin_.cancel(cancel_ec);
        ctx_.restart();
        while (!result && ctx_.run_one()) {
        }

        return asio::error::timed_out;
    }

    return *result;
}

// runs the operation that sets `result` until it has completed, or until the engine has been silent for too long
bool UciEngine::completes_in_time(const std::optional<error_code> &result) {
    const auto deadline = std::chrono::steady_clock::now() + max_silence_;

    ctx_.restart();
    while (!result && ctx_.run_one_until(deadline)) {
    }

    return result.has_value();
}
