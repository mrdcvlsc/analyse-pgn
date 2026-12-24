#include "uci_lines.hpp"

#include <charconv>
#include <sstream>
#include <stdexcept>
#include <system_error>

namespace {

// std::from_chars reports malformed text, which std::atoi would have turned into 0, a level score
std::optional<int> to_number(const std::string &text) {
    int number            = 0;
    const auto *text_end  = text.data() + text.size();
    const auto [end, ec]  = std::from_chars(text.data(), text_end, number);

    return (ec == std::errc{} && end == text_end) ? std::optional<int>(number) : std::nullopt;
}

} // namespace

std::string parse_bestmove(const std::string &line) {
    std::istringstream words(line);
    std::string bestmove_word, move;

    // moves are 4 characters long, or 5 for promotions (e.g. "e7e8q"), so they must not be cut to a fixed length
    words >> bestmove_word >> move;
    return (bestmove_word == "bestmove") ? move : "";
}

std::optional<SearchScore> parse_score(const std::string &line) {
    std::istringstream words(line);
    std::string word;

    if (!(words >> word) || word != "info") {
        return std::nullopt;
    }

    while (words >> word && word != "string") {
        std::string kind, value;

        if (word != "score" || !(words >> kind >> value)) {
            continue;
        }

        const auto number = to_number(value);

        if (!number || (kind != "cp" && kind != "mate")) {
            throw std::runtime_error("unexpected score in the chess engine's output: " + line);
        }

        SearchScore score;
        (kind == "cp" ? score.centipawns : score.mate_in_moves) = *number;
        return score;
    }

    return std::nullopt;
}

std::string continuation_after(const std::string &line, const std::string &best_move) {
    const auto pv = line.find(" pv "); // with the spaces: "multipv 1" must not match
    if (pv == std::string::npos || best_move.empty()) {
        return "";
    }

    const auto best_move_index = line.find(best_move, pv);
    if (best_move_index == std::string::npos) {
        return "";
    }

    auto continuation = line.substr(best_move_index + best_move.size());
    if (!continuation.empty() && continuation.front() == ' ') {
        continuation.erase(0, 1);
    }

    return continuation;
}

std::optional<UciOption> parse_option(const std::string &line) {
    std::istringstream words(line);
    std::string option_word, name_word, word;

    if (!(words >> option_word >> name_word) || option_word != "option" || name_word != "name") {
        return std::nullopt;
    }

    // a name can have spaces in it ("Clear Hash"), the word "type" ends it
    UciOption option;
    while (words >> word && word != "type") {
        option.name += (option.name.empty() ? "" : " ") + word;
    }

    while (words >> word) {
        if (word == "max" && words >> word) {
            option.max = to_number(word);
        }
    }

    return option;
}
