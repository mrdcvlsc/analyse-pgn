# Bug: apgn only ended a game at a result it knows (1-0, 0-1, 1/2-1/2, *).
#  - a game without one, such as a double forfeit (0-0), swallowed the game
#    after it: the complete game's tags and moves were added to the forfeit,
#    pgn-extract then rejected the mix, and the complete game was lost;
#  - pgn-extract drops the moves of a game without a result. When it is the
#    last one of a file (a download that was cut off), apgn left it out without
#    any message and exited with status 0.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

write_file("${WORK_DIR}/plan.txt" [=[
0 e2e4 cp:30 cp:30
1 e7e5 cp:0 cp:0
2 f1c4 cp:30 cp:30
3 b8c6 cp:0 cp:0
4 d1h5 cp:30 cp:30
5 g8f6 cp:0 cp:0
6 h5f7 mate:1 mate:1
]=])

# game_pgn(<var> <event> <result tag> <moves and result>)
function(game_pgn var event result_tag movetext)
    set(${var} "[Event \"${event}\"]
[Site \"?\"]
[Date \"????.??.??\"]
[Round \"?\"]
[White \"C\"]
[Black \"D\"]
[Result \"${result_tag}\"]

${movetext}
" PARENT_SCOPE)
endfunction()

# check(<what> <file content>): one of the two games has no result, the other is Scholar's mate
function(check what content)
    file(REMOVE "${WORK_DIR}/analyzed-games.pgn" "${WORK_DIR}/analyzed-stats-games.json")
    write_file("${WORK_DIR}/games.pgn" "${content}")

    apgn_run(result output
        ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
        ARGS --engine "${FAKE_ENGINE}" games.pgn)

    assert_contains("${output}" "could not read 1 of the 2 games" "${what}: the game without a result is reported")
    assert_equal("${result}" "1" "${what}: exit status")

    read_file(analysed "${WORK_DIR}/analyzed-games.pgn")
    assert_contains("${analysed}" "Qxf7#" "${what}: the complete game is analysed and saved")
    count_matches(games "${analysed}" "\\[Event ")
    assert_equal("${games}" "1" "${what}: only the complete game is in the output")
    assert_not_contains("${analysed}" "Without a result" "${what}: the two games are not mixed up")

    read_file(stats "${WORK_DIR}/analyzed-stats-games.json")
    assert_not_contains("${stats}" "Without a result" "${what}: the statistics are for the complete game only")
endfunction()

game_pgn(forfeit "Without a result" "0-0" "1. d4 d5 0-0")
check("a double forfeit" "${forfeit}\n${SCHOLARS_MATE_PGN}")

game_pgn(forfeit_no_moves "Without a result" "0-0" "0-0")
check("a double forfeit without moves" "${forfeit_no_moves}\n${SCHOLARS_MATE_PGN}")

game_pgn(no_marker "Without a result" "1-0" "1. d4 d5 2. c4")
check("no result after the moves" "${no_marker}\n${SCHOLARS_MATE_PGN}")
check("a file that was cut off" "${SCHOLARS_MATE_PGN}\n${no_marker}")

game_pgn(no_result "Without a result" "?" "1. d4 d5 2. c4")
check("no result anywhere" "${no_result}\n${SCHOLARS_MATE_PGN}")

# a game won by forfeit has a result but no moves: it is complete, and stays in the output
game_pgn(won_by_forfeit "Won by forfeit" "1-0" "1-0")
write_file("${WORK_DIR}/games.pgn" "${won_by_forfeit}\n${SCHOLARS_MATE_PGN}")
apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
    ARGS --engine "${FAKE_ENGINE}" games.pgn)
assert_equal("${result}" "0" "a game won by forfeit is not an error")
read_file(analysed "${WORK_DIR}/analyzed-games.pgn")
assert_contains("${analysed}" "Won by forfeit" "a game won by forfeit stays in the output")
assert_contains("${analysed}" "Qxf7#" "the game after it is analysed")
