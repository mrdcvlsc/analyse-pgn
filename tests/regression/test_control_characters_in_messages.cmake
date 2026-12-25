# Bug: apgn showed pgn-extract's messages as they were. They repeat the tags of
# a game, so a pgn file from somebody else could send control sequences to the
# terminal: move the cursor over earlier output, change the window title, ...
#
# The messages of a debug build (DEBUG_LOG) show whole games, so this test
# checks more in a debug build than in a release build.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

string(ASCII 27 escape)
string(ASCII 7 bell)

# the king cannot reach e3 from e1: pgn-extract describes the game in its messages while apgn loads the file
write_file("${WORK_DIR}/games.pgn" "${SCHOLARS_MATE_PGN}
[Event \"${escape}]0;a new title${bell}\"]
[Site \"?\"]
[Date \"????.??.??\"]
[Round \"?\"]
[White \"${escape}[2Jcleared\"]
[Black \"D\"]
[Result \"*\"]

1. e4 e5 2. Ke3 *
")

# in the second file the first game, with the same tags, is rejected while apgn saves it: 2. f1c4 (the engine's best
# move at ply 2) is illegal after 1. d4 d5
write_file("${WORK_DIR}/rejected.pgn" "[Event \"${escape}]0;a new title${bell}\"]
[Site \"?\"]
[Date \"????.??.??\"]
[Round \"?\"]
[White \"${escape}[2Jcleared\"]
[Black \"D\"]
[Result \"*\"]

1. d4 d5 2. c4 *
")

write_file("${WORK_DIR}/plan.txt" "${SCHOLARS_MATE_PLAN}")

foreach(file games.pgn rejected.pgn)
    apgn_run(result output
        ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
        ARGS --engine "${FAKE_ENGINE}" ${file})
    assert_contains("${output}" "[2Jcleared - D" "${file}: pgn-extract's message is shown")
    assert_not_contains("${output}" "${escape}" "${file}: without the escape character")
    assert_not_contains("${output}" "${bell}" "${file}: without the bell character")
endforeach()
