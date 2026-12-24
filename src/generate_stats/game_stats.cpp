#include "game_stats.hpp"

#include "../utils/logger.hpp"
#include "../utils/messages.hpp"
#include "../utils/output_file.hpp"
#include "tag_text.hpp"

#include <glaze/glaze.hpp>

#include <cstddef>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

// JSON does not allow control characters in text, glaze only escapes them when asked to
struct StatsJson : glz::opts {
    bool escape_control_characters = true;
};

} // namespace

GameStats game_stats(const ChessGame &game, const GameAnalysis &analysis) {
    GameStats stats;

    for (const auto &[tag, value] : game.tags) {
        stats.tags.emplace_back(tag, tag_text(value));
    }

    for (std::size_t i = 0; i < analysis.players.size(); i++) {
        const auto &player = analysis.players[i];

        // a side with no analysed moves (e.g. excluded with --player) has no accuracy, leave it out
        if (player.centipawns.empty()) {
            continue;
        }

        PlayerStats player_stats;
        player_stats.player_color = (i == 0) ? "white" : "black";
        player_stats.centipawns   = player.centipawns;

        double total_label_weight = 0.0;

        // in rank order, the order of the Label enum
        for (const auto &[label, count] : player.label_counts) {
            const auto &label_info = assessment::info(label);

            total_label_weight += count * label_info.weight;
            player_stats.move_stats.emplace_back(label_info.text, count);
        }

        player_stats.accuracy = total_label_weight / static_cast<double>(player.centipawns.size());
        DEBUG_LOG(player_stats.player_color + " accuracy : " + std::to_string(player_stats.accuracy));

        stats.player_stats.push_back(player_stats);
    }

    return stats;
}

void save_stats(const FileStats &file_stats, const std::filesystem::path &json_file) {
    std::string json;
    if (const auto error = glz::write<StatsJson{{.prettify = true}}>(file_stats, json)) {
        throw std::runtime_error("unable to write the statistics as JSON: " + glz::format_error(error, json));
    }

    OutputFile output(json_file);
    {
        std::ofstream file(output.temporary_path());
        file << json;
        file.close();

        if (!file) {
            throw std::runtime_error("unable to write the statistics file '" + printable(json_file) + "'");
        }
    }
    output.commit();

    std::cout << "stats written to '" << printable(json_file) << "' successfully.\n";
}
