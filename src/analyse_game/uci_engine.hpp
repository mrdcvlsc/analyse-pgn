#pragma once

#include "../utils/process_utils.hpp"
#include "search_result.hpp"
#include "uci_lines.hpp"

#include <boost/asio/io_context.hpp>
#include <boost/asio/readable_pipe.hpp>
#include <boost/asio/streambuf.hpp>
#include <boost/asio/writable_pipe.hpp>
#include <boost/process/v2/process.hpp>

#include <chrono>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// a running uci chess engine: the constructor starts it and sets its options, and quit() stops it. a failure to
// talk to the engine throws std::runtime_error, and the engine cannot be used after that. the destructor stops an
// engine that is still running.
class UciEngine {
  public:
    // how long the engine may write nothing before apgn asks whether it still responds, and then how long it has
    // to answer that. clearing a large hash table is the longest an engine is silent in normal use.
    static constexpr std::chrono::seconds MAX_SILENCE{60};

    // `hash_size_mb` and `thread_count` are limited to what the engine allows
    UciEngine(const std::filesystem::path &executable,
        int hash_size_mb,
        int thread_count,
        std::chrono::milliseconds max_silence = MAX_SILENCE);

    UciEngine(const UciEngine &)            = delete;
    UciEngine &operator=(const UciEngine &) = delete;

    // call it before the first search of every game: the engine forgets what it knows about the game before
    void new_game();

    // searches a position to `depth`, only the move `search_move` when it is not empty. `position_command` is a
    // uci command, e.g. "position startpos moves e2e4 e7e5".
    SearchResult search(const std::string &position_command, int depth, const std::string &search_move = "");

    // asks the engine to exit and gives it a few seconds, then stops it
    void quit();

  private:
    // sets an option to `value`, or to the most the engine allows; returns false when it has no such option
    bool set_option(const std::string &name, int value);

    void send(const std::string &command, const std::string &what_failed);
    std::string read_line(const std::string &what_failed);

    error_code write(const std::string &text);
    bool completes_in_time(const std::optional<error_code> &result);

    std::filesystem::path executable_;
    std::chrono::milliseconds max_silence_;
    std::vector<UciOption> options_; // the options the engine lists
    int unanswered_isready_ = 0;     // how many `isready` commands the engine has not answered yet

    asio::io_context ctx_;
    asio::readable_pipe stdout_;
    asio::writable_pipe stdin_;
    asio::streambuf stdout_buffer_;
    process::process process_;
};
