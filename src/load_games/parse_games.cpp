#include "parse_games.hpp"

#include <algorithm>
#include <istream>
#include <sstream>
#include <utility>

namespace {

bool is_result(const std::string &word) {
    return word == "1-0" || word == "0-1" || word == "1/2-1/2" || word == "*";
}

// adds the tag in a line such as [White "Kasparov"] to `game`
void add_tag(ChessGame &game, const std::string &line) {
    const auto name_end    = line.find(' ');
    const auto value_start = line.find('"');
    const auto value_end   = line.rfind('"');

    if (name_end != std::string::npos && value_start != std::string::npos && value_end > value_start) {
        game.tags.emplace_back(
            line.substr(1, name_end - 1), line.substr(value_start + 1, value_end - value_start - 1));
    }
}

// a game as pgn-extract describes it in its messages, without the tags it does not have
std::string description_of(const ChessGame &game) {
    const auto tag = [&](const std::string &name) {
        const auto found = std::find_if(
            game.tags.begin(), game.tags.end(), [&](const auto &candidate) { return candidate.first == name; });
        return (found == game.tags.end()) ? std::string() : found->second;
    };

    return tag("White") + " - " + tag("Black") + " " + tag("Event") + " " + tag("Site") + " " + tag("Date") + " ";
}

} // namespace

std::vector<ChessGame> parse_games(std::istream &pgn) {
    std::vector<ChessGame> games;
    ChessGame game;
    std::string line;

    // a tag line that follows anything else than a tag line starts a new game, even when the game before it had no
    // result: that game must not take in the tags and moves of this one
    bool in_tags = false;

    while (std::getline(pgn, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        if (!line.empty() && line.front() == '[') {
            if (!in_tags) {
                game    = ChessGame();
                in_tags = true;
            }

            add_tag(game, line);
            continue;
        }

        in_tags = false;

        std::istringstream words(line);
        std::string word;

        while (words >> word) {
            game.moves.push_back(word);

            if (is_result(word)) {
                games.push_back(std::move(game));
                game = ChessGame();
                break;
            }
        }
    }

    return games;
}

ExtractReport parse_report(const std::vector<std::string> &message_lines) {
    ExtractReport report;
    bool after_missing_result = false; // whether the line before this one describes a game without a result

    for (std::size_t i = 0; i < message_lines.size(); i++) {
        if (i > 0 && message_lines[i - 1] == "Missing result.") {
            report.games_without_result.push_back(message_lines[i]);
            after_missing_result = true;
            continue;
        }

        // the summary at the end: "N game(s) matched out of M."
        std::istringstream words(message_lines[i]);
        std::size_t matched = 0, processed = 0;
        std::string game_word, matched_word, out_word, of_word;

        if (words >> matched >> game_word >> matched_word >> out_word >> of_word >> processed &&
            matched_word == "matched" && out_word == "out" && of_word == "of") {
            // pgn-extract does not count a game without a result at the end of the file. it goes on to describe
            // every other game again before anything else, so the summary only follows directly for that one
            report.games_in_file = processed + (after_missing_result ? 1 : 0);
        }

        after_missing_result = false;
    }

    return report;
}

void remove_games_without_result(std::vector<ChessGame> &games, const ExtractReport &report) {
    for (const auto &description : report.games_without_result) {
        // only the result is left of the moves; a game that was won by forfeit looks the same, but it is not in the
        // report
        const auto found = std::find_if(games.begin(), games.end(), [&](const ChessGame &game) {
            return game.moves.size() == 1 && description_of(game) == description;
        });

        if (found != games.end()) {
            games.erase(found);
        }
    }
}
