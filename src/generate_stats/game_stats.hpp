#pragma once

#include "../analyse_game/game_analysis.hpp"
#include "../chess_game.hpp"

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

// the content of a statistics file; the names of the members are its JSON keys

struct PlayerStats {
    std::string player_color; // "white" or "black"
    double accuracy = 0.0;    // 0 to 1, the average weight of the labels of the player's moves
    std::vector<std::pair<std::string, int>> move_stats; // how many moves got each label, best label first
    std::vector<int> centipawns;                         // the score of each move
};

struct GameStats {
    std::vector<std::pair<std::string, std::string>> tags;
    std::vector<PlayerStats> player_stats; // only the players with analysed moves
};

struct FileStats {
    std::vector<GameStats> games;
};

GameStats game_stats(const ChessGame &game, const GameAnalysis &analysis);

// writes `file_stats` to `json_file`, throws std::runtime_error when that fails
void save_stats(const FileStats &file_stats, const std::filesystem::path &json_file);
