# Bug: when the statistics file cannot be written, generate_stats() prints an
# error but apgn still exits with status 0, so scripts cannot tell that the
# statistics are missing.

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

# a directory where the statistics file should go cannot be opened as a file
file(MAKE_DIRECTORY "${WORK_DIR}/analyzed-stats-game.json")

apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
    ARGS --engine "${FAKE_ENGINE}" game.pgn)

assert_contains("${output}" "analyzed-stats-game.json" "the error must name the statistics file")
if(result EQUAL 0)
    fail("apgn must exit with an error when the statistics could not be written")
endif()

# the analysed games are still saved
read_file(analysed "${WORK_DIR}/analyzed-game.pgn")
assert_contains("${analysed}" "Qxf7#" "the analysed game is still saved")
