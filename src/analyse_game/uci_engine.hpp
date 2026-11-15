#pragma once

#include "../utils/process_utils.hpp"
#include "search_result.hpp"

#include <boost/asio/io_context.hpp>
#include <boost/asio/readable_pipe.hpp>
#include <boost/asio/streambuf.hpp>
#include <boost/asio/writable_pipe.hpp>
#include <boost/process/v2/process.hpp>

#include <filesystem>
#include <string>

// a running uci chess engine: the constructor starts it and sets it up (uci, options, isready, ucinewgame), and
// quit() stops it. a failure to talk to the engine throws std::runtime_error.
class UciEngine {
  public:
    UciEngine(const std::filesystem::path &executable, int hash_size_mb, int threads);

    UciEngine(const UciEngine &)            = delete;
    UciEngine &operator=(const UciEngine &) = delete;

    // sends a `position ...` command, e.g. "position startpos moves e2e4 e7e5"
    void set_position(const std::string &position_command);

    // searches the current position to `depth`, only the move `search_move` when it is not empty
    SearchResult search(int depth, const std::string &search_move = "");

    // sends `quit` and waits a few seconds for the engine to exit, stopping it after that; returns its exit
    // status, or -1 when it is not known
    int quit();

  private:
    void send(const std::string &command, const std::string &what_failed);
    std::string read_line(const std::string &what_failed);

    std::filesystem::path executable_;
    asio::io_context ctx_;
    asio::readable_pipe stdout_;
    asio::writable_pipe stdin_;
    process::process process_;
    asio::streambuf stdout_buffer_;
};
