# Bug: when pgn-extract cannot read a game while loading a pgn file (an illegal
# move in it), it leaves that game out and still exits with status 0. apgn
# analysed the other games, reported success and exited with 0, with no warning
# of its own that a game was skipped.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# the second game has an illegal move: the king cannot reach e3 from e1
write_file("${WORK_DIR}/games.pgn" "${SCHOLARS_MATE_PGN}
[Event \"Illegal move\"]
[Site \"?\"]
[Date \"????.??.??\"]
[Round \"?\"]
[White \"C\"]
[Black \"D\"]
[Result \"*\"]

1. e4 e5 2. Ke3 *
")

write_file("${WORK_DIR}/plan.txt" [=[
0 e2e4 cp:30 cp:30
1 e7e5 cp:0 cp:0
2 f1c4 cp:30 cp:30
3 b8c6 cp:0 cp:0
4 d1h5 cp:30 cp:30
5 g8f6 cp:0 cp:0
6 h5f7 mate:1 mate:1
]=])

apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
    ARGS --engine "${FAKE_ENGINE}" games.pgn)

assert_contains("${output}" "could not read 1 of the 2 games" "apgn must say that a game was not read")
assert_contains("${output}" "Ke3" "pgn-extract's own message about the illegal move is still shown")
if(result EQUAL 0)
    fail("apgn must exit with an error when a game in the file could not be read")
endif()

# the readable game is still analysed and saved, with its statistics
read_file(analysed "${WORK_DIR}/analyzed-games.pgn")
assert_contains("${analysed}" "Qxf7#" "the readable game is still analysed and saved")
assert_exists("${WORK_DIR}/analyzed-stats-games.json" "the statistics are still written")
