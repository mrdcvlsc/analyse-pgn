// Unit tests: apgn's functions called directly, without pgn-extract. The engine
// wrapper is tested with fake_engine, whose path is the only argument. Built by
// CMake as `unit_tests`; it exits with status 1 and names every failed check.

#include "../../src/analyse_game/analyse_game.hpp"
#include "../../src/analyse_game/analysed_pgn.hpp"
#include "../../src/analyse_game/annotate_move.hpp"
#include "../../src/analyse_game/assess_move.hpp"
#include "../../src/analyse_game/uci_engine.hpp"
#include "../../src/analyse_game/uci_lines.hpp"
#include "../../src/generate_stats/game_stats.hpp"
#include "../../src/generate_stats/tag_text.hpp"
#include "../../src/load_games/parse_games.hpp"
#include "../../src/utils/messages.hpp"
#include "../../src/utils/output_file.hpp"
#include "../../src/utils/pawns_text.hpp"

#include <chrono>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool ok, const std::string &what) {
    if (!ok) {
        std::cerr << "FAILED: " << what << '\n';
        failures++;
    }
}

void check_equal(const std::string &actual, const std::string &expected, const std::string &what) {
    if (actual != expected) {
        std::cerr << "FAILED: " << what << "\n  expected: [" << expected << "]\n  actual:   [" << actual << "]\n";
        failures++;
    }
}

using assessment::Label;
using assessment::Status;

// the label of a move that scores `played_cp`, `played_minus_best_cp` more than the best move
Label label_of(int played_minus_best_cp, int played_cp, int played_mate_in = 0, int best_mate_in = 0) {
    return assessment::assess_move({played_cp, played_mate_in}, {played_cp - played_minus_best_cp, best_mate_in})
        .label;
}

void test_assess_move() {
    check(label_of(0, 30) == Label::Brilliant, "the best move in a level game is brilliant !!!");
    check(label_of(0, -200) == Label::AccurateBest, "the best move in a losing game is accurate !!!");
    check(label_of(10, 40) == Label::Brilliant, "a move that scores above the engine's best is the best move");
    check(label_of(-5, 25) == Label::Excellent, "5 centipawns worse is excellent !!");
    check(label_of(-50, 0) == Label::Inaccurate, "50 centipawns worse is inaccurate ?");
    check(label_of(-180, 20) == Label::BigMistake, "180 centipawns worse is mistake ???");
    check(label_of(-300, -100) == Label::Blunder, "300 centipawns worse into a lost game is a blunder");
    check(label_of(-300, 200) == Label::Missed, "300 centipawns worse but still winning is a missed win");
    check(label_of(-300, -300, 0, -3) == Label::AccurateBest,
        "avoiding the engine's mating line while losing (#19)");
    check(label_of(20, 20, 0, -3) == Label::Brilliant, "avoiding the engine's mating line in a level game (#19)");
    check(label_of(0, 0, 3, 3) == Label::Brilliant, "mating as fast as the engine");
    check(label_of(0, 0, 4, 2) == Label::Missed, "mating slower than the engine");
    check(label_of(0, 0, -2, 0) == Label::Blunder, "allowing a mate the engine's move did not");

    check(assessment::assess_move({151, 0}, {151, 0}).status == Status::Winning, "+1.51 is winning");
    check(assessment::assess_move({116, 0}, {116, 0}).status == Status::Advantage, "+1.16 is an advantage");
    check(assessment::assess_move({115, 0}, {115, 0}).status == Status::Uncertain, "+1.15 is uncertain");
    check(assessment::assess_move({0, -1}, {0, 0}).status == Status::Losing, "being mated is losing");

    check_equal(assessment::info(Label::BigMistake).text, "mistake ???", "the mistake ??? label text");
    check(assessment::info(Label::BigMistake).weight == 0.05, "mistake ??? has its own accuracy weight");
    check(assessment::info(Label::Mistake).weight == 0.10, "mistake ?? has its own accuracy weight");
    check_equal(assessment::position_nag(Status::Losing, false), "$18", "black losing is $18 (+-) for white");
}

MoveAnalysis analysis(const std::string &played,
    SearchScore played_score,
    const std::string &best_move,
    SearchScore best_score,
    bool white_to_move) {
    const auto assessed = assessment::assess_move(played_score, best_score);

    return {played, played_score, SearchResult{best_move, "d7d5", best_score}, assessed, white_to_move};
}

void test_annotate_move() {
    const auto e4 = analysis("e2e4", {25, 0}, "d2d4", {30, 0}, true);

    check_equal(annotate_move(e4, OutputMode::Apgn, OutputMode::Apgn),
        " { excellent !! UNCERTAIN CP:25 }  (d2d4 { was the best move CP:30, followed by } d7d5 ) ",
        "apgn's own words and score, with the best-move variation");
    check_equal(annotate_move(e4, OutputMode::Std, OutputMode::Std),
        " $10 { [%eval 0.25] }  (d2d4 { [%eval 0.30] } d7d5 ) ", "standard NAGs and eval tags only");

    const auto e5 = analysis("e7e5", {-30, 0}, "e7e5", {-30, 0}, false);
    check_equal(annotate_move(e5, OutputMode::Apgn, OutputMode::Std), " { [%eval 0.30] brilliant !!! UNCERTAIN } ",
        "a black move's eval tag is from white's point of view; the best move has no variation");

    const auto mate = analysis("h5f7", {0, 1}, "h5f7", {0, 1}, true);
    check_equal(annotate_move(mate, OutputMode::Std, OutputMode::Std), " $1 $18 ",
        "a move that delivers mate has no eval tag, so no comment is left at all");

    const auto above = analysis("e2e4", {40, 0}, "d2d4", {30, 0}, true);
    check_equal(annotate_move(above, OutputMode::Apgn, OutputMode::Apgn), " { brilliant !!! UNCERTAIN CP:40 } ",
        "a worse engine move is not shown as the best move");
}

void test_analysed_pgn() {
    const ChessGame game{{{"Event", "Test"}, {"Result", "1-0"}}, {"e2e4", "e7e5"}, "1-0"};
    GameAnalysis analysis;
    analysis.annotations = {" { brilliant !!! UNCERTAIN CP:30 } ", ""};

    check_equal(analysed_pgn(game, analysis),
        "[ Event \"Test\" ]\n[ Result \"1-0\" ]\n\ne2e4 { brilliant !!! UNCERTAIN CP:30 } e7e5 1-0\n",
        "tags, then each move with its annotation or a separator, then the result");
}

void test_pawns_text() {
    check_equal(pawns_text(0), "0.00", "zero");
    check_equal(pawns_text(-5), "-0.05", "a small negative score");
    check_equal(pawns_text(214, true), "+2.14", "a positive score with its sign");
    check_equal(pawns_text(-1130, true), "-11.30", "a negative score with its sign");
}

void test_analyse_game() {
    const ChessGame game{{{"White", "A"}}, {"e2e4", "a7b8Q", "g1f3"}, "*"};

    // answers with "a2a3" as the best move of every position, 0.50 better than the move played
    std::vector<std::string> searches;
    const Search search = [&](const std::string &position_command, const std::string &search_move) {
        searches.push_back(position_command + " | " + search_move);
        return search_move.empty() ? SearchResult{"a2a3", "", {60, 0}} : SearchResult{search_move, "", {10, 0}};
    };

    AnalysisOptions options;
    options.player_filter = Side::Black;
    const auto black      = analyse_game(game, search, options);

    check(searches.size() == 2,
        "only black's move is searched, once for the best move and once for the move played");
    check_equal(searches.at(0), "position startpos moves e2e4 | ", "the position before the move");
    check_equal(searches.at(1), "position startpos moves e2e4 | a7b8q", "a promotion as uci engines write it");
    check(black.players[0].centipawns.empty(), "white has no analysed moves");
    check(black.players[1].centipawns == std::vector<int>{10}, "the score of black's move");
    check(black.players[1].label_counts.at(Label::Inaccurate) == 1, "the label of black's move");
    check(black.annotations.at(0).empty() && !black.annotations.at(1).empty(), "only black's move is annotated");

    const auto stats = game_stats(game, black);
    check(stats.player_stats.size() == 1 && stats.player_stats[0].player_color == "black",
        "the statistics leave out a player without analysed moves");
    check(stats.player_stats.at(0).accuracy == 0.15, "the accuracy is the average weight of the labels");

    options             = {};
    options.min_loss_cp = 51;
    const auto all      = analyse_game(game, search, options);
    check(all.annotations.at(0).empty() && all.annotations.at(2).empty(),
        "a loss below --min-loss is not annotated");
    check(all.players[0].centipawns.size() == 2, "but it is counted");

    options                  = {};
    options.stop_at_score_cp = 10;
    check(analyse_game(game, search, options).players[1].centipawns.empty(),
        "the analysis stops at --stop-at-score");
}

void test_parse_games() {
    std::istringstream pgn("[Event \"No result\"]\r\n\r\ne2e4 0-0\r\n\r\n"
                           "[Event \"Two lines\"]\n[White \"The \\\"A\\\" player\"]\n\ne2e4 e7e5\ng1f3 1/2-1/2\n\n"
                           "[Event \"Cut off\"]\n\ne2e4\n");
    const auto games = parse_games(pgn);

    check(games.size() == 1, "only the game with a result is read");
    if (games.size() == 1) {
        check_equal(games[0].tags.at(0).second, "Two lines", "the tags of a game");
        check_equal(games[0].tags.at(1).second, "The \\\"A\\\" player", "a tag keeps its escaped quotes");
        check(games[0].moves.size() == 3, "the moves of both lines");
        check_equal(games[0].result, "1/2-1/2", "the result");
    }

    const auto report = parse_report({"Processing a.pgn", "Missing result.", "A - B x y z ", "A - B x y z ",
        "C - D x y z ", "Missing result.", "E - F x y z ", "2 games matched out of 3."});
    check(report.games_without_result.size() == 2, "the games without a result");
    check(report.games_in_file == 4, "a cut-off last game is counted too");
}

void test_uci_lines() {
    check_equal(parse_bestmove("bestmove e7e8q ponder a2a3"), "e7e8q", "the best move, a promotion");
    check_equal(parse_bestmove("info string bestmove e2e4"), "", "an info string is not an answer");

    const auto score = parse_score("info depth 3 multipv 1 score mate -2 nodes 5 pv e2e4");
    check(score && score->mate_in_moves == -2 && score->centipawns == 0, "a mate score");
    check(!parse_score("info string score cp 12"), "an info string has no score");
    check(!parse_score("info depth 3 currmove e2e4"), "an info line without a score");

    bool thrown = false;
    try {
        parse_score("info depth 3 score cp none");
    } catch (const std::exception &) {
        thrown = true;
    }
    check(thrown, "a score that is not a number is an error");

    check_equal(continuation_after("info multipv 1 pv e2e4 e7e5 g1f3", "e2e4"), "e7e5 g1f3",
        "the moves after the best one");

    const auto hash = parse_option("option name Hash type spin default 16 min 1 max 131072");
    check(hash && hash->name == "Hash" && hash->max == 131072, "a number option");
    const auto button = parse_option("option name Clear Hash type button");
    check(button && button->name == "Clear Hash" && !button->max, "a name of two words, without a maximum");
    check(!parse_option("id name Fake"), "a line that lists no option");
}

void set_environment(const char *name, const char *value) {
#if defined(_WIN32)
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

// an engine that says nothing for this long has to answer `isready`
const auto SHORT_SILENCE = std::chrono::milliseconds(200);

void test_uci_engine(const std::string &fake_engine, const std::string &plan_file) {
    set_environment("FAKE_ENGINE_PLAN", plan_file.c_str());

    set_environment("FAKE_ENGINE_MODE", "slow_search");
    {
        UciEngine engine(fake_engine, 16, 1, SHORT_SILENCE);
        engine.new_game();
        const auto result = engine.search("position startpos moves", 1);
        check_equal(result.best_move, "e2e4", "a search that takes long is waited for");
        engine.new_game();
        check(engine.search("position startpos moves", 1).score.centipawns == 30, "and the engine stays usable");
        engine.quit();
    }

    set_environment("FAKE_ENGINE_MODE", "silent_search");
    std::string error;
    try {
        UciEngine engine(fake_engine, 16, 1, SHORT_SILENCE);
        engine.new_game();
        engine.search("position startpos moves", 1);
    } catch (const std::exception &caught) {
        error = caught.what();
    }
    check(error.find("the chess engine stopped responding") != std::string::npos,
        "an engine that hangs is an error, got: " + error);

    set_environment("FAKE_ENGINE_MODE", "normal");
}

void test_output_files() {
    const auto folder = std::filesystem::temp_directory_path() / "apgn-unit-tests-missing-folder";

    // the folder disappeared after apgn checked it
    bool thrown = false;
    try {
        save_stats(FileStats{}, folder / "stats.json");
    } catch (const std::exception &) {
        thrown = true;
    }
    check(thrown, "statistics that cannot be written are an error");

    thrown = false;
    try {
        require_writable(folder / "stats.json");
    } catch (const std::exception &) {
        thrown = true;
    }
    check(thrown, "a file in a folder that does not exist is not writable");
}

void test_text() {
    check_equal(tag_text("The \\\"Open\\\" \\\\"), "The \"Open\" \\", "pgn escapes");
    check_equal(tag_text("Jos\xe9"), "Jos\xc3\xa9", "Latin-1 becomes UTF-8");
    check_equal(tag_text("Jos\xc3\xa9"), "Jos\xc3\xa9", "UTF-8 stays as it is");
    check_equal(printable(std::string("a\x1b[2Jb\xc2\x9b\tc\xc3\xa9")), "a?[2Jb?\tc\xc3\xa9",
        "control characters");
    check_equal(printable_lines("a\x1b[2J\r\nb\rc\n\nd"), "a?[2J\nb?c\n\nd", "only line breaks are kept");
    check_equal(printable_lines("a\n"), "a\n", "a line break at the end is kept");
}

} // namespace

int main(int argc, char *argv[]) {
    if (argc != 3) {
        std::cerr << "usage: unit_tests <fake_engine executable> <plan file>\n";
        return 2;
    }

    test_analyse_game();
    test_parse_games();
    test_uci_lines();
    test_uci_engine(argv[1], argv[2]);
    test_output_files();
    test_text();
    test_assess_move();
    test_annotate_move();
    test_analysed_pgn();
    test_pawns_text();

    if (failures) {
        std::cerr << failures << " unit test check(s) failed\n";
        return 1;
    }

    std::cout << "all unit test checks passed\n";
    return 0;
}
