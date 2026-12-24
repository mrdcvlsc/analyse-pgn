#pragma once

#include "../analyse_game/analyse_game.hpp"
#include "../analyse_game/uci_engine.hpp"

#include <filesystem>
#include <optional>

// analyses games with one engine, which is started again after a failure. when it keeps failing, the games after
// that are not tried any more.
class GameAnalyser {
  public:
    // starts the engine, throws std::runtime_error when it does not work
    GameAnalyser(const std::filesystem::path &chess_engine_exe, const AnalysisOptions &options);

    // nothing when the analysis failed; it has printed why then, except after giving up
    std::optional<GameAnalysis> analyse(const ChessGame &game, const std::string &game_name);

    bool has_given_up() const;

    // stops the engine
    void finish();

  private:
    void start_engine();

    std::filesystem::path chess_engine_exe_;
    AnalysisOptions options_;
    std::optional<UciEngine> engine_;
    int failures_in_a_row_ = 0;
};
