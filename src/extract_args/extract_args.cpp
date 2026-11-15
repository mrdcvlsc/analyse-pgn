#include "extract_args.hpp"
#include "checks.hpp"
#include "get_defaults.hpp"

#include "../utils/get_exe_dir.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

// a pgn file is recognised by its extension (".pgn", any letter case), not by "pgn" appearing anywhere in the path
static bool is_pgn_file(const std::string &argument) {
    auto extension = std::filesystem::path(argument).extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    return extension == ".pgn";
}

// --move-symbols and --eval-format take one of "std", "apgn" or "both"
static OutputMode flag_output_mode(const std::string &flag, const std::string &value) {
    if (value == "apgn") {
        return OutputMode::Apgn;
    } else if (value == "std") {
        return OutputMode::Std;
    } else if (value == "both") {
        return OutputMode::Both;
    }

    throw_invalid_value(flag.substr(2) + " value", flag, value);
}

static std::string output_mode_text(OutputMode mode) {
    switch (mode) {
    case OutputMode::Std:
        return "std";
    case OutputMode::Both:
        return "both";
    default:
        return "apgn";
    }
}

// the longest possible legal chess game is under 9,000 moves
static const int MAX_MOVE_NUMBER = 10'000;

// "0.50" for 50 centipawns, for messages about flags whose value is given in pawns
static std::string pawns_text(int centipawns) {
    const auto whole     = centipawns / 100;
    const auto remainder = centipawns % 100;

    return std::to_string(whole) + "." + ((remainder < 10) ? "0" : "") + std::to_string(remainder);
}

// converts a flag value in pawns that is_pawn_number() accepted ("0.5", "2.00") into centipawns,
// and throws std::invalid_argument when it is outside [min_centipawns, max_centipawns]
static int flag_pawns(const std::string &flag, const std::string &value, int min_centipawns, int max_centipawns) {
    const auto dot = value.find('.');

    // leading zeros do not change the value ("0001.50" is 1.50), so they must not count towards the
    // length check below; is_pawn_number() guarantees at least one digit before the '.'
    auto whole_text        = value.substr(0, dot);
    const auto first_digit = whole_text.find_first_not_of('0');
    whole_text             = (first_digit == std::string::npos) ? std::string("0") : whole_text.substr(first_digit);

    auto fraction_text = (dot == std::string::npos) ? std::string() : value.substr(dot + 1);
    fraction_text.resize(2, '0'); // "5" is 50 centipawns, "05" is 5

    // a whole part this long cannot be in range, and would overflow the conversion below
    const long long whole = (whole_text.size() > 9) ? static_cast<long long>(max_centipawns) + 1
                                                    : std::stoll(whole_text);

    const long long centipawns = whole * 100 + std::stoll(fraction_text);

    if (centipawns < min_centipawns || centipawns > max_centipawns) {
        throw std::invalid_argument(flag + " " + value + ": the value of " + flag + " must be between " +
                                    pawns_text(min_centipawns) + " and " + pawns_text(max_centipawns) + " pawns");
    }

    return static_cast<int>(centipawns);
}

// converts a flag value that is_number() accepted (digits only) and throws std::invalid_argument
// when it is outside [min, max], so nonsense values never reach the engine or overflow `int`
static int flag_number(const std::string &flag, const std::string &value, int min, int max) {
    const auto first_digit = value.find_first_not_of('0');
    const auto digits      = (first_digit == std::string::npos) ? std::string("0") : value.substr(first_digit);

    // more than 10 digits cannot be a valid value, compare the rest as a 64-bit number
    const long long number = (digits.size() > 10) ? static_cast<long long>(max) + 1 : std::stoll(digits);

    if (number < min || number > max) {
        throw std::invalid_argument(flag + " " + value + ": the value of " + flag + " must be between " +
                                    std::to_string(min) + " and " + std::to_string(max));
    }

    return static_cast<int>(number);
}

std::pair<ArgPaths, UciOptions> extract_args(int argc, char *argv[]) {

    auto default_values   = get_defaults();
    auto chess_engine_exe = default_values.first;
    auto options          = default_values.second;

    auto arg_paths = ArgPaths{};

    std::vector<std::string> arguments;

    for (int i = 1; i < argc; i++) {
        arguments.push_back(argv[i]);
    }

    auto player_text = "Both";

    for (int i = 0; i < std::ssize(arguments); i++) {
        if (arguments[i] == "--engine") {
            require_flag_value(i, arguments.size(), arguments[i]);
            if (std::filesystem::exists(arguments[++i])) {
                chess_engine_exe = arguments[i];
            } else {
                throw_invalid_value("engine value", arguments[i - 1], arguments[i]);
            }
        } else if (arguments[i] == "--threads") {
            require_flag_value(i, arguments.size(), arguments[i]);
            if (is_number(arguments[++i])) {
                options.threads = flag_number(arguments[i - 1], arguments[i], 1, 1024);
            } else {
                throw_invalid_value("threads value", arguments[i - 1], arguments[i]);
            }
        } else if (arguments[i] == "--depth") {
            require_flag_value(i, arguments.size(), arguments[i]);
            if (is_number(arguments[++i])) {
                options.depth = flag_number(arguments[i - 1], arguments[i], 1, 100);
            } else {
                throw_invalid_value("depth value", arguments[i - 1], arguments[i]);
            }
        } else if (arguments[i] == "--hash-size") {
            require_flag_value(i, arguments.size(), arguments[i]);
            if (is_number(arguments[++i])) {
                options.hash_size_mb = flag_number(arguments[i - 1], arguments[i], 1, 33'554'432);
            } else {
                throw_invalid_value("hash-size value", arguments[i - 1], arguments[i]);
            }
        } else if (arguments[i] == "--player") {
            require_flag_value(i, arguments.size(), arguments[i]);
            i++;

            if (arguments[i] == "Both") {
                options.player_filter = Side::Both;
                player_text           = "Both";
            } else if (arguments[i] == "White") {
                options.player_filter = Side::White;
                player_text           = "White";
            } else if (arguments[i] == "Black") {
                options.player_filter = Side::Black;
                player_text           = "Black";
            } else {
                throw_invalid_value("player value", arguments[i - 1], arguments[i]);
            }
        } else if (arguments[i] == "--min-loss") {
            require_flag_value(i, arguments.size(), arguments[i]);
            if (is_pawn_number(arguments[++i])) {
                options.min_loss_cp = flag_pawns(arguments[i - 1], arguments[i], 0, 1'000);
            } else {
                throw_invalid_value("min-loss value", arguments[i - 1], arguments[i]);
            }
        } else if (arguments[i] == "--stop-at-score") {
            require_flag_value(i, arguments.size(), arguments[i]);
            if (is_pawn_number(arguments[++i])) {
                options.stop_at_score_cp = flag_pawns(arguments[i - 1], arguments[i], 1, 10'000);
            } else {
                throw_invalid_value("stop-at-score value", arguments[i - 1], arguments[i]);
            }
        } else if (arguments[i] == "--move-symbols") {
            require_flag_value(i, arguments.size(), arguments[i]);
            i++;
            options.move_symbols = flag_output_mode(arguments[i - 1], arguments[i]);
        } else if (arguments[i] == "--eval-format") {
            require_flag_value(i, arguments.size(), arguments[i]);
            i++;
            options.eval_format = flag_output_mode(arguments[i - 1], arguments[i]);
        } else if (arguments[i] == "--analyse-start-on-move") {
            require_flag_value(i, arguments.size(), arguments[i]);
            if (is_number(arguments[++i])) {
                options.start_on_move = flag_number(arguments[i - 1], arguments[i], 0, MAX_MOVE_NUMBER);
            } else {
                throw_invalid_value("analyse-start-on-move value", arguments[i - 1], arguments[i]);
            }
        } else if (arguments[i] == "--analyse-until-move") {
            require_flag_value(i, arguments.size(), arguments[i]);
            if (is_number(arguments[++i])) {
                options.until_move = flag_number(arguments[i - 1], arguments[i], 1, MAX_MOVE_NUMBER);
            } else {
                throw_invalid_value("analyse-until-move value", arguments[i - 1], arguments[i]);
            }
        } else if (is_pgn_file(arguments[i])) {
            auto pgn_file_arg = std::filesystem::path(arguments[i]);
            std::cout << "pgn file detected : " << pgn_file_arg << '\n';
            arg_paths.chess_pgn_files.push_back(pgn_file_arg);
        } else {
            std::cout << "ignoring the unknown parameter '" << arguments[i] << "'\n";
        }
    }

    arg_paths.chess_engine_exe = chess_engine_exe;

    std::cout << "\n================= flag values ================\n";

    std::cout << "\nengine                 : " << chess_engine_exe.string()
              << "\nthreads                : " << options.threads << "\ndepth                  : " << options.depth
              << "\nhash size              : " << options.hash_size_mb
              << "\nplayer to analyse      : " << player_text
              << "\nstart analysis on move : " << options.start_on_move
              << "\nanalyse until move     : " << options.until_move
              << "\nminimum loss annotated : " << pawns_text(options.min_loss_cp) << " pawns"
              << "\nstop at score          : "
              << ((options.stop_at_score_cp > 0) ? (pawns_text(options.stop_at_score_cp) + " pawns")
                                                 : std::string("off"))
              << "\nmove symbols           : " << output_mode_text(options.move_symbols)
              << "\neval format            : " << output_mode_text(options.eval_format) << "\n\n";

    if (options.depth > 12) {
        std::cout << "NOTE: depth is set greater than 12!!!\n"
                     "      analysis might take longer...\n\n";
    }

    if (arg_paths.chess_pgn_files.size() == 0) {
        throw std::invalid_argument("no pgn files detected to analyse, early exit");
    } else {
        std::cout << "\n============ pgn files to analyse ============\n";

        int number = 1;
        for (const auto &pgn_files : arg_paths.chess_pgn_files) {
            std::cout << number++ << ".) " << pgn_files.string() << '\n';
        }
    }

    std::cout << "\n==============================================\n";

    return std::make_pair(arg_paths, options);
}