# Bugs in how apgn wrote its two output files:
#  - they were written in place, so a run that failed while saving destroyed the
#    files of an earlier run, and two runs at once could mix their output;
#  - apgn only noticed after the whole analysis that it could not write them.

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

# 1. a folder where an output file should go: reported before the engine is started, whichever of the two it is
foreach(blocked analyzed-game.pgn analyzed-stats-game.json)
    file(MAKE_DIRECTORY "${WORK_DIR}/${blocked}")
    file(REMOVE "${WORK_DIR}/commands.txt")

    apgn_run(result output
        ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt FAKE_ENGINE_LOG=${WORK_DIR}/commands.txt
        ARGS --engine "${FAKE_ENGINE}" game.pgn)

    assert_equal("${result}" "1" "${blocked}: exit status when it cannot be written")
    assert_contains("${output}" "${blocked}" "${blocked}: the error names the file")
    assert_not_exists("${WORK_DIR}/commands.txt" "${blocked}: noticed before the analysis")
    file(REMOVE_RECURSE "${WORK_DIR}/${blocked}")
endforeach()

file(GLOB files RELATIVE "${WORK_DIR}" "${WORK_DIR}/*")
list(FILTER files EXCLUDE REGEX "^apgn-run-|^game.pgn$|^plan.txt$")
assert_equal("${files}" "" "checking the output files leaves nothing behind")

# 2. a run without a single finished game leaves the files of an earlier run alone
write_file("${WORK_DIR}/analyzed-game.pgn" "earlier analysis\n")
write_file("${WORK_DIR}/analyzed-stats-game.json" "earlier statistics\n")
write_file("${WORK_DIR}/failing-plan.txt" "0 exit cp:0 cp:0\n")
apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/failing-plan.txt
    ARGS --engine "${FAKE_ENGINE}" game.pgn)
assert_equal("${result}" "1" "exit status when no game could be analysed")
read_file(analysed "${WORK_DIR}/analyzed-game.pgn")
assert_equal("${analysed}" "earlier analysis\n" "the earlier analysis is kept")
read_file(stats "${WORK_DIR}/analyzed-stats-game.json")
assert_equal("${stats}" "earlier statistics\n" "the earlier statistics are kept")

# 3. a run that works replaces them, and leaves no temporary file
apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
    ARGS --engine "${FAKE_ENGINE}" game.pgn)
assert_equal("${result}" "0" "exit status")
read_file(analysed "${WORK_DIR}/analyzed-game.pgn")
assert_contains("${analysed}" "Qxf7#" "the new analysis replaces the earlier one")
file(GLOB files RELATIVE "${WORK_DIR}" "${WORK_DIR}/*.tmp")
assert_equal("${files}" "" "no temporary file is left behind")
