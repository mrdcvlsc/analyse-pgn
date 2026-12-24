# Bugs in how apgn read a UCI engine's answers:
#  - an engine that does not support `go ... searchmoves` answered with its own
#    best move, and apgn took that score as the score of the move played: every
#    move looked like the best one;
#  - without any score before `bestmove` (or with an `info string` that only
#    mentions one), apgn went on with a score of 0;
#  - whatever line came first after `isready` was taken as `readyok`, so every
#    later answer was read one line too early.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

write_file("${WORK_DIR}/game.pgn" "${SCHOLARS_MATE_PGN}")

# the move played is never the engine's best move, except the mate
write_file("${WORK_DIR}/plan.txt" [=[
0 d2d4 cp:30 cp:10
1 d7d5 cp:0 cp:-10
2 g1f3 cp:30 cp:10
3 g8f6 cp:0 cp:-10
4 g1f3 cp:30 cp:10
5 g7g6 cp:0 mate:-1
6 h5f7 mate:1 mate:1
]=])

# run(<mode> <result var> <output var>)
function(run mode result_var output_var)
    file(REMOVE "${WORK_DIR}/analyzed-game.pgn" "${WORK_DIR}/analyzed-stats-game.json")
    apgn_run(result output
        ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt FAKE_ENGINE_MODE=${mode}
        ARGS --engine "${FAKE_ENGINE}" game.pgn)
    set(${result_var} "${result}" PARENT_SCOPE)
    set(${output_var} "${output}" PARENT_SCOPE)
endfunction()

run(ignore_searchmoves result output)
assert_equal("${result}" "1" "an engine without searchmoves cannot be used")
assert_contains("${output}" "searchmoves" "the error says what the engine does not support")
assert_not_exists("${WORK_DIR}/analyzed-game.pgn" "no analysis with wrong scores is written")

run(no_score result output)
assert_equal("${result}" "1" "an engine that gives no score cannot be used")
assert_contains("${output}" "without a score" "the error says that the score is missing")

foreach(mode info_string_score info_before_readyok)
    run(${mode} result output)
    assert_equal("${result}" "0" "${mode}: exit status")
    read_file(analysed "${WORK_DIR}/analyzed-game.pgn")
    assert_matches("${analysed}" "1\\. e4 {[^}]*CP:10 }" "${mode}: the score of the first move")
    assert_matches("${analysed}" "Qxf7# {[^}]*MATE_IN:1 }" "${mode}: the score of the last move")
endforeach()
