// A scripted UCI chess engine for the apgn regression tests.
//
// It is built by CMake next to apgn (target `fake_engine`) and passed to the
// tests as FAKE_ENGINE. apgn starts the engine without arguments, so the
// behaviour is driven by environment variables (inherited from apgn):
//
// FAKE_ENGINE_PLAN
//     Path to a plan file. Each non-empty line not starting with '#' is
//
//         <ply> <bestmove> <best_score> <player_score>
//
//     <ply> is the number of moves in the current position (0 = start).
//     Scores are written as cp:<n> or mate:<n>, from the side to move.
//     A plain `go` answers with <bestmove> and <best_score>; a
//     `go ... searchmoves <move>` answers with <move> and <player_score>.
//     With `exit` as <bestmove> the engine exits instead of answering.
//
// FAKE_ENGINE_OPTIONS
//     The options the engine lists, separated by '|', each written like
//     "Hash type spin default 16 min 1 max 128". None by default.
//
// FAKE_ENGINE_LOG
//     Path to a file every command the engine receives is appended to.
//
// FAKE_ENGINE_MODE
//     normal                 (default) behave as described above.
//     exit_on_start          exit immediately, before printing anything.
//     no_banner              print nothing until the first command, as
//                            UCI allows (Stockfish prints a banner first).
//     info_string_after_pv   after the scored `info` line, print an
//                            `info string` line before `bestmove`, as
//                            real engines do (e.g. Stockfish NNUE notes).
//     info_string_bestmove   before the scored `info` line, print an
//                            `info string` line that mentions bestmove.
//     info_string_score      after the scored `info` line, print an
//                            `info string` line that looks like a score.
//     info_before_readyok    print an `info string` line before `readyok`.
//     ignore_searchmoves     answer `go ... searchmoves` like a plain `go`.
//     no_score               print `bestmove` without a scored `info` line.
//     silent_search          never answer anything again after a `go`.
//     slow_search            answer a `go` only after the next `isready`, as
//                            an engine that searches for a long time does.

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct PlannedSearch {
    std::string bestmove;
    std::string best_score;
    std::string player_score;
};

[[noreturn]] void fail(const std::string &message) {
    std::cerr << "fake engine: " << message << '\n';
    std::exit(2);
}

std::string environment(const char *name) {
    const char *value = std::getenv(name);
    return value ? value : "";
}

std::vector<std::string> split_words(const std::string &line) {
    std::istringstream stream(line);
    return {std::istream_iterator<std::string>(stream), std::istream_iterator<std::string>()};
}

std::map<int, PlannedSearch> load_plan(const std::string &path) {
    std::map<int, PlannedSearch> plan;
    if (path.empty()) {
        return plan;
    }

    std::ifstream plan_file(path);
    if (!plan_file) {
        fail("cannot open plan file " + path);
    }

    std::string line;
    while (std::getline(plan_file, line)) {
        const auto words = split_words(line);
        if (words.empty() || words[0][0] == '#') {
            continue;
        }
        if (words.size() != 4) {
            fail("bad plan line: " + line);
        }
        plan[std::stoi(words[0])] = PlannedSearch{words[1], words[2], words[3]};
    }

    return plan;
}

// "cp:37" -> "cp 37", "mate:-2" -> "mate -2"
std::string uci_score(const std::string &token) {
    const auto colon = token.find(':');
    const auto kind  = token.substr(0, colon);
    if (colon == std::string::npos || (kind != "cp" && kind != "mate")) {
        fail("bad score token: " + token);
    }
    return kind + " " + token.substr(colon + 1);
}

std::vector<std::string> split(const std::string &text, char separator) {
    std::istringstream stream(text);
    std::vector<std::string> parts;
    std::string part;

    while (std::getline(stream, part, separator)) {
        parts.push_back(part);
    }

    return parts;
}

void send(const std::string &line) {
    std::cout << line << '\n' << std::flush;
}

} // namespace

int main() {
    auto mode = environment("FAKE_ENGINE_MODE");
    if (mode.empty()) {
        mode = "normal";
    }

    const std::vector<std::string> modes = {"normal", "exit_on_start", "no_banner", "info_string_after_pv",
        "info_string_bestmove", "info_string_score", "info_before_readyok", "ignore_searchmoves", "no_score",
        "silent_search", "slow_search"};

    if (std::find(modes.begin(), modes.end(), mode) == modes.end()) {
        fail("unknown FAKE_ENGINE_MODE: " + mode);
    }
    if (mode == "exit_on_start") {
        return 0;
    }

    const auto plan     = load_plan(environment("FAKE_ENGINE_PLAN"));
    const auto options  = split(environment("FAKE_ENGINE_OPTIONS"), '|');
    const auto log_path = environment("FAKE_ENGINE_LOG");
    int ply             = 0;

    // slow_search: the answer to the last `go`, held back until the next `isready`
    std::vector<std::string> held_back;

    if (mode != "no_banner") {
        send("Fake UCI engine for apgn tests");
    }

    std::string line;
    while (std::getline(std::cin, line)) {
        const auto words = split_words(line);
        if (words.empty()) {
            continue;
        }
        const auto &command = words[0];

        if (!log_path.empty()) {
            std::ofstream(log_path, std::ios::app) << line << '\n';
        }

        if (command == "uci") {
            send("id name FakeEngine");
            send("id author apgn tests");
            for (const auto &option : options) {
                send("option name " + option);
            }
            send("uciok");
        } else if (command == "isready") {
            if (mode == "info_before_readyok") {
                send("info string still loading");
            }
            send("readyok");
            for (const auto &answer : held_back) {
                send(answer);
            }
            held_back.clear();
        } else if (command == "position") {
            const auto moves = std::find(words.begin(), words.end(), "moves");
            ply = (moves == words.end()) ? 0 : static_cast<int>(std::distance(moves, words.end()) - 1);
        } else if (command == "go") {
            const auto planned = plan.find(ply);
            if (planned == plan.end()) {
                std::cerr << "fake engine: no plan for ply " << ply << '\n';
                send("bestmove (none)");
                continue;
            }

            if (planned->second.bestmove == "exit") {
                return 3;
            }

            auto move  = planned->second.bestmove;
            auto score = planned->second.best_score;

            const auto searchmoves = std::find(words.begin(), words.end(), "searchmoves");
            if (mode != "ignore_searchmoves" && searchmoves != words.end() &&
                std::next(searchmoves) != words.end()) {
                move  = *std::next(searchmoves);
                score = planned->second.player_score;
            }

            std::vector<std::string> answer;

            if (mode == "info_string_bestmove") {
                answer.push_back("info string searching for the bestmove");
            }
            if (mode != "no_score") {
                answer.push_back(
                    "info depth 1 seldepth 1 multipv 1 score " + uci_score(score) + " nodes 1 pv " + move);
            }
            if (mode == "info_string_after_pv") {
                answer.push_back("info string fake engine finished searching");
            }
            if (mode == "info_string_score") {
                answer.push_back("info string the score cp is not final");
            }
            answer.push_back("bestmove " + move);

            if (mode == "silent_search") {
                // keep reading (a write to the engine must not fail), but say nothing more
                while (std::getline(std::cin, line)) {
                }
                return 0;
            } else if (mode == "slow_search") {
                held_back = answer;
                continue;
            }

            for (const auto &answer_line : answer) {
                send(answer_line);
            }
        } else if (command == "quit") {
            return 0;
        }
    }

    return 0;
}
