# Bug: a flag apgn does not know (a typing mistake such as --dept 20) was
# ignored with a message, and the analysis ran with the default value.
# --help and --version only worked as the only argument.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

write_file("${WORK_DIR}/game.pgn" "${SCHOLARS_MATE_PGN}")
write_file("${WORK_DIR}/plan.txt" [=[
0 e2e4 cp:30 cp:30
1 e7e5 cp:0 cp:0
2 f1c4 cp:30 cp:30
3 b8c6 cp:0 cp:0
4 d1h5 cp:30 cp:30
5 g8f6 cp:0 cp:0
6 h5f7 mate:1 mate:1
]=])

foreach(flag --dept -depth)
    apgn_run(result output ARGS ${flag} 20 game.pgn)
    assert_equal("${result}" "1" "exit status for ${flag}")
    assert_contains("${output}" "unknown flag '${flag}'" "${flag} is reported")
    assert_not_exists("${WORK_DIR}/analyzed-game.pgn" "nothing is analysed with ${flag}")
endforeach()

apgn_run(result output ARGS game.pgn --help)
assert_equal("${result}" "0" "--help after another argument")
assert_contains("${output}" "--hash-size [N]" "--help after another argument prints the help")

# no move is left between these two
apgn_run(result output ARGS --analyse-start-on-move 20 --analyse-until-move 10 game.pgn)
assert_equal("${result}" "1" "an empty range of moves")
assert_contains("${output}" "--analyse-start-on-move 20 is after --analyse-until-move 10" "the error names both flags")

# the names of a side in any letter case
foreach(player white White BLACK)
    apgn_run(result output
        ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
        ARGS --engine "${FAKE_ENGINE}" --player ${player} game.pgn)
    assert_equal("${result}" "0" "--player ${player}")
endforeach()
