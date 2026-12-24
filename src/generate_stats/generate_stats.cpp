#include "generate_stats.hpp"

#include "../analyse_game/assess_move.hpp"
#include "../utils/logger.hpp"
#include "../utils/messages.hpp"
#include "tag_text.hpp"

#include <glaze/glaze.hpp>

#include <array>
#include <fstream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace {

// JSON does not allow control characters in text, glaze only escapes them when asked to
struct StatsJson : glz::opts {
    bool escape_control_characters = true;
};

} // namespace

bool generate_stats(std::vector<ChessGame> &chess_games, const std::string &stat_file) {
    JsonStats json_stats;

    for (auto &chess_game : chess_games) {

        std::array<double, 2> total_player_score{0.0, 0.0};
        std::array<double, 2> total_player_moves{0.0, 0.0};
        std::array<double, 2> accuracies{0.0, 0.0};

        if (chess_game.player_move_centipawn.size() != chess_game.best_move_centipawn.size()) {
            std::cerr << "unable to generate stat file, best move and player move count didn't match\n";
            return false;
        }

        GameStats game_stats;

        for (const auto &[tag, value] : chess_game.tags) {
            game_stats.tags.emplace_back(tag, tag_text(value));
        }

        std::vector<PlayerStats> player_stats;

        for (int curr_player = 0; curr_player < 2; curr_player++) {
            PlayerStats player_stat;

            if (curr_player == 0) {
                player_stat.player_color = "white";
            } else {
                player_stat.player_color = "black";
            }

            for (const auto [turn, centipawn] : chess_game.player_move_centipawn) {
                if ((turn + chess_game.first_player) % 2 == curr_player) {
                    player_stat.centipawns.push_back(static_cast<int>(centipawn));
                }
            }

            // in rank order, the order of the Label enum
            for (const auto &[label, count] : chess_game.label_counts.at(curr_player)) {
                const auto &label_info = assessment::info(label);

                total_player_moves.at(curr_player) += count;
                total_player_score.at(curr_player) += count * label_info.weight;

                player_stat.move_stats.push_back(std::make_pair(std::string(label_info.text), count));
            }

            // a side with no analysed moves (e.g. excluded with --player) has no accuracy, leave it out
            if (total_player_moves.at(curr_player) == 0.0) {
                continue;
            }

            player_stat.accuracy = total_player_score.at(curr_player) / total_player_moves.at(curr_player);
            player_stats.push_back(player_stat);
        }

        game_stats.player_stats = player_stats;
        json_stats.games.push_back(game_stats);

        // calculate average

        for (int i = 0; i < 2; i++) {
            if (total_player_moves.at(i) == 0.0) {
                continue;
            }

            DEBUG_LOG("====================================================");

            accuracies.at(i) = total_player_score.at(i) / total_player_moves.at(i);
            DEBUG_LOG(std::string("Color ") + (i == 0 ? "White" : "Black") +
                      " accuracy : " + std::to_string(accuracies.at(i)) + "\n");

            DEBUG_LOG(std::string("Color ") + (i == 0 ? "White" : "Black") +
                      " player total score : " + std::to_string(total_player_score.at(i)) + "\n");
        }
    }

    std::string json;
    if (const auto error = glz::write<StatsJson{{.prettify = true}}>(json_stats, json)) {
        warn("unable to write the statistics as JSON: " + glz::format_error(error, json));
        return false;
    }

    std::ofstream output_file(stat_file);
    output_file << json;
    output_file.close();

    if (!output_file) {
        warn("unable to write the statistics file '" + printable(stat_file) + "'");
        return false;
    }

    std::cout << "stats written to '" << stat_file << "' successfully." << '\n';
    return true;
}
