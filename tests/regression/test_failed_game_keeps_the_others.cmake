# Bug: one failure ended the whole run. When the engine stopped in the middle
# of a file, every game analysed before it was lost, and the files after it
# were not analysed; a missing file was only noticed when its turn came, after
# hours of analysis of the files before it.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# seven more moves than Scholar's mate: the engine exits at ply 8, which only this game reaches
set(longer_game [=[[Event "Engine stops"]
[Site "?"]
[Date "????.??.??"]
[Round "?"]
[White "C"]
[Black "D"]
[Result "*"]

1. e4 e5 2. Bc4 Nc6 3. Qh5 g6 4. Qf3 Nf6 5. Ne2 *
]=])

write_file("${WORK_DIR}/plan.txt" [=[
0 e2e4 cp:30 cp:30
1 e7e5 cp:0 cp:0
2 f1c4 cp:30 cp:30
3 b8c6 cp:0 cp:0
4 d1h5 cp:30 cp:30
5 g8f6 cp:0 cp:0
6 h5f7 mate:1 mate:1
7 g8f6 cp:0 cp:0
8 exit cp:0 cp:0
]=])

write_file("${WORK_DIR}/first.pgn" "${SCHOLARS_MATE_PGN}\n${longer_game}\n${SCHOLARS_MATE_PGN}")
write_file("${WORK_DIR}/second.pgn" "${SCHOLARS_MATE_PGN}")

# 1. the engine stops during the second of three games
apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
    ARGS --engine "${FAKE_ENGINE}" first.pgn second.pgn)

assert_equal("${result}" "1" "a game that could not be analysed makes the run fail")
assert_contains("${output}" "game 2 of 3 could not be analysed" "the failed game is reported")
assert_contains("${output}" "error: 1 game(s) could not be analysed" "the summary counts it")

read_file(analysed "${WORK_DIR}/analyzed-first.pgn")
count_matches(games "${analysed}" "Qxf7#")
assert_equal("${games}" "2" "the games before and after the failed one are analysed and saved")
assert_not_contains("${analysed}" "Engine stops" "half an analysis is not saved")
read_file(stats "${WORK_DIR}/analyzed-stats-first.json")
string(JSON games LENGTH "${stats}" games)
assert_equal("${games}" "2" "the statistics are for the analysed games")
assert_exists("${WORK_DIR}/analyzed-second.pgn" "the next file is analysed too")

# 2. an engine that fails every time is given up on, instead of once per game
set(many_games "${SCHOLARS_MATE_PGN}")
foreach(i RANGE 1 6)
    string(APPEND many_games "\n${longer_game}")
endforeach()
write_file("${WORK_DIR}/many.pgn" "${many_games}")
file(REMOVE "${WORK_DIR}/analyzed-second.pgn")

apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
    ARGS --engine "${FAKE_ENGINE}" many.pgn second.pgn)

assert_equal("${result}" "1" "exit status when the engine keeps failing")
assert_contains("${output}" "failed 3 times in a row" "apgn says why it stops")
count_matches(attempts "${output}" "could not be analysed: ")
assert_equal("${attempts}" "3" "the engine is tried three times")
read_file(analysed "${WORK_DIR}/analyzed-many.pgn")
assert_contains("${analysed}" "Qxf7#" "what was finished is saved")
assert_not_exists("${WORK_DIR}/analyzed-second.pgn" "the next file is not tried")

# 3. a file that does not exist is reported before any analysis
file(REMOVE "${WORK_DIR}/analyzed-second.pgn")
apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
    ARGS --engine "${FAKE_ENGINE}" second.pgn missing.pgn)
assert_equal("${result}" "1" "exit status when a pgn file does not exist")
assert_contains("${output}" "missing.pgn" "the missing file is named")
assert_not_exists("${WORK_DIR}/analyzed-second.pgn" "nothing is analysed before the arguments are right")
