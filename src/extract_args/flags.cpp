#include "flags.hpp"

#include "../utils/messages.hpp"
#include "../utils/pawns_text.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <optional>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace {

// the longest possible legal chess game is under 9,000 moves
const int MAX_MOVE_NUMBER = 10'000;

[[noreturn]] void throw_invalid_value(const std::string &flag, const std::string &value) {
    throw std::invalid_argument(
        "invalid " + flag.substr(2) + " value '" + printable(value) + "' given in the flag " + flag);
}

[[noreturn]] void throw_out_of_range(const std::string &flag,
    const std::string &value,
    const std::string &min,
    const std::string &max) {
    throw std::invalid_argument(
        flag + " " + value + ": the value of " + flag + " must be between " + min + " and " + max);
}

bool is_digits(const std::string &text) {
    // <cctype> needs an unsigned char value: a non-ascii byte is a negative char, which is undefined behaviour
    return !text.empty() &&
           std::all_of(text.begin(), text.end(), [](unsigned char character) { return std::isdigit(character); });
}

// the number in a text of digits, nothing when it does not fit in an int
std::optional<int> to_int(const std::string &digits) {
    int number           = 0;
    const auto [end, ec] = std::from_chars(digits.data(), digits.data() + digits.size(), number);
    return (ec == std::errc{}) ? std::optional<int>(number) : std::nullopt;
}

int read_number(const std::string &flag, const std::string &value, int min, int max) {
    if (!is_digits(value)) {
        throw_invalid_value(flag, value);
    }

    const auto number = to_int(value);
    if (!number || *number < min || *number > max) {
        throw_out_of_range(flag, value, std::to_string(min), std::to_string(max));
    }

    return *number;
}

// a value in pawns, "0.5" or "2.00", in centipawns
int read_centipawns(const std::string &flag, const std::string &value, int min_cp, int max_cp) {
    const auto dot   = value.find('.');
    const auto whole = value.substr(0, dot);
    auto fraction    = (dot == std::string::npos) ? std::string("0") : value.substr(dot + 1);

    if (!is_digits(whole) || !is_digits(fraction) || fraction.size() > 2) {
        throw_invalid_value(flag, value);
    }

    fraction.resize(2, '0'); // "5" is 50 centipawns, "05" is 5

    // the largest value allowed is far below this limit, which keeps the multiplication in range
    const auto pawns     = to_int(whole);
    const int centipawns = (pawns && *pawns <= max_cp) ? *pawns * 100 + *to_int(fraction) : max_cp + 1;

    if (centipawns < min_cp || centipawns > max_cp) {
        throw_out_of_range(flag, value, pawns_text(min_cp), pawns_text(max_cp) + " pawns");
    }

    return centipawns;
}

using Lines = std::vector<std::string>;

Flag number_flag(const std::string &name,
    const Lines &description,
    const std::string &shown_name,
    int AnalysisOptions::*option,
    int min,
    int max,
    const std::string &default_note = "",
    bool default_depends_on_system  = false) {
    return {name, "[N]", description, shown_name, std::to_string(min) + " to " + std::to_string(max), default_note,
        default_depends_on_system,
        [=](Arguments &arguments, const std::string &value) {
            arguments.options.*option = read_number(name, value, min, max);
        },
        [=](const Arguments &arguments) { return std::to_string(arguments.options.*option); }};
}

// `off_text` is shown for a value of 0 when it is not empty
Flag pawns_flag(const std::string &name,
    const Lines &description,
    const std::string &shown_name,
    int AnalysisOptions::*option,
    int min_cp,
    int max_cp,
    const std::string &default_note,
    const std::string &off_text = "") {
    return {name, "[N]", description, shown_name,
        pawns_text(min_cp) + " to " + pawns_text(max_cp) + " pawns, up to two decimals", default_note, false,
        [=](Arguments &arguments, const std::string &value) {
            arguments.options.*option = read_centipawns(name, value, min_cp, max_cp);
        },
        [=](const Arguments &arguments) {
            const int centipawns = arguments.options.*option;
            return (centipawns == 0 && !off_text.empty()) ? off_text : pawns_text(centipawns) + " pawns";
        }};
}

template <typename Enum> using Choices = std::vector<std::pair<std::string, Enum>>;

// a flag with a few words as its values, in any letter case
template <typename Enum>
Flag choice_flag(const std::string &name,
    const Lines &description,
    const std::string &shown_name,
    Enum AnalysisOptions::*option,
    const Choices<Enum> &choices) {
    std::string value_hint;
    for (const auto &[word, choice] : choices) {
        value_hint += (value_hint.empty() ? "[" : "|") + word;
    }

    return {name, value_hint + "]", description, shown_name, "", "", false,
        [=](Arguments &arguments, const std::string &value) {
            auto lower_case = value;
            std::transform(lower_case.begin(), lower_case.end(), lower_case.begin(),
                [](unsigned char character) { return static_cast<char>(std::tolower(character)); });

            for (const auto &[word, choice] : choices) {
                if (word == lower_case) {
                    arguments.options.*option = choice;
                    return;
                }
            }

            throw_invalid_value(name, value);
        },
        [=](const Arguments &arguments) {
            for (const auto &[word, choice] : choices) {
                if (choice == arguments.options.*option) {
                    return word;
                }
            }

            return std::string();
        }};
}

const Choices<Side> SIDES = {{"both", Side::Both}, {"white", Side::White}, {"black", Side::Black}};

const Choices<OutputMode> OUTPUT_MODES = {{"std", OutputMode::Std}, {"apgn", OutputMode::Apgn},
    {"both", OutputMode::Both}};

Flag engine_flag() {
    const std::string name = "--engine";

    return {name, "[PATH]", {"path to the UCI chess engine executable", "used for the analysis."}, "engine", "",
        "<apgn folder>/bin/engines/stockfish[.exe] (stockfish 11)", true,
        [=](Arguments &arguments, const std::string &value) {
            if (!std::filesystem::exists(value)) {
                throw_invalid_value(name, value);
            }

            arguments.chess_engine_exe = value;
        },
        [](const Arguments &arguments) { return printable(arguments.chess_engine_exe); }};
}

} // namespace

const std::vector<Flag> &all_flags() {
    static const std::vector<Flag> flags = {
        engine_flag(),

        choice_flag("--player", {"the player whose moves are analysed."}, "player to analyse",
            &AnalysisOptions::player_filter, SIDES),

        pawns_flag("--min-loss",
            {"do not annotate a move that is less than N pawns worse",
                "than the engine's best move; a move involving a", "forced mate is always annotated."},
            "minimum loss annotated", &AnalysisOptions::min_loss_cp, 0, 1'000, "annotate every analysed move"),

        pawns_flag("--stop-at-score",
            {"stop analysing a game once its score reaches +N or",
                "-N pawns, or the player who moved has a forced",
                "mate; the moves after it are left unannotated."},
            "stop at score", &AnalysisOptions::stop_at_score_cp, 1, 10'000, "analyse every move", "off"),

        choice_flag("--move-symbols",
            {"how to write the move assessment:", "standard NAGs, apgn's own words, or both."}, "move symbols",
            &AnalysisOptions::move_symbols, OUTPUT_MODES),

        choice_flag("--eval-format",
            {"how to write the score of a move: a", "standard [%eval] tag, apgn's own text,", "or both."},
            "eval format", &AnalysisOptions::eval_format, OUTPUT_MODES),

        number_flag("--analyse-start-on-move",
            {"the first move that is analysed, the", "moves before it are left unannotated."},
            "start analysis on move", &AnalysisOptions::start_on_move, 0, MAX_MOVE_NUMBER,
            "0 and 1 are both the first move"),

        number_flag("--analyse-until-move", {"the last move that is analysed."}, "analyse until move",
            &AnalysisOptions::until_move, 1, MAX_MOVE_NUMBER, "every move of any real game"),

        number_flag("--depth",
            {"how deep the chess engine searches: a larger number",
                "gives a better analysis, but takes more time."},
            "depth", &AnalysisOptions::depth, 1, 100),

        number_flag("--threads",
            {"how many threads the chess engine uses. More threads are",
                "faster, up to the number of threads the CPU has. An", "engine can allow fewer."},
            "threads", &AnalysisOptions::thread_count, 1, 1'024, "~75% of the CPU's threads", true),

        number_flag("--hash-size",
            {"the size of the chess engine's hash table, in megabytes", "(MB). An engine can allow less."},
            "hash size", &AnalysisOptions::hash_size_mb, 1, 33'554'432),
    };

    return flags;
}
