#include "game_analyser.hpp"

#include <exception>
#include <iostream>

namespace {

// an engine that fails this often without finishing a game in between will not analyse the next one either
const int MAX_FAILURES_IN_A_ROW = 3;

} // namespace

GameAnalyser::GameAnalyser(const std::filesystem::path &chess_engine_exe, const AnalysisOptions &options)
    : chess_engine_exe_(chess_engine_exe), options_(options) {
    start_engine();
}

std::optional<GameAnalysis> GameAnalyser::analyse(const ChessGame &game, const std::string &game_name) {
    if (has_given_up()) {
        return std::nullopt;
    }

    try {
        if (!engine_) {
            start_engine();
        }

        engine_->new_game();

        const auto search = [&](const std::string &position_command, const std::string &search_move) {
            return engine_->search(position_command, options_.depth, search_move);
        };

        const auto analysis = analyse_game(game, search, options_);
        failures_in_a_row_  = 0;
        return analysis;
    } catch (const std::exception &error) {
        // what the engine is doing is not known any more, so the next game gets a new one
        engine_.reset();
        failures_in_a_row_++;

        std::cerr << "\nerror: " << game_name << " could not be analysed: " << error.what() << '\n';

        if (has_given_up()) {
            std::cerr << "error: the chess engine failed " << failures_in_a_row_
                      << " times in a row, the remaining games are not analysed\n";
        }

        return std::nullopt;
    }
}

bool GameAnalyser::has_given_up() const {
    return failures_in_a_row_ >= MAX_FAILURES_IN_A_ROW;
}

void GameAnalyser::finish() {
    if (engine_) {
        engine_->quit();
        engine_.reset();
    }
}

void GameAnalyser::start_engine() {
    engine_.emplace(chess_engine_exe_, options_.hash_size_mb, options_.thread_count);
}
