#pragma once

#include <filesystem>
#include <string>
#include <vector>

// a temporary file for the messages of one pgn-extract run, instead of apgn's standard error: apgn reads there how
// many games pgn-extract left out, and shows the messages without control characters. the file is deleted with the
// object.
class PgnExtractLog {
  public:
    PgnExtractLog();
    ~PgnExtractLog();

    PgnExtractLog(const PgnExtractLog &)            = delete;
    PgnExtractLog &operator=(const PgnExtractLog &) = delete;

    const std::filesystem::path &path() const { return path_; }

    // prints the messages to standard error, and returns their lines. call it once pgn-extract has exited.
    std::vector<std::string> show() const;

  private:
    std::filesystem::path path_;
};
