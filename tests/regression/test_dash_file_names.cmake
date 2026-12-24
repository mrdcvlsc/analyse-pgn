# Bug: apgn handed pgn file names to pgn-extract as they were typed. A name
# that starts with '-' was read as an option instead: "-omine.pgn" means
# "write the output to mine.pgn" (-o), so it emptied the file mine.pgn, and
# pgn-extract then waited for a game on apgn's standard input.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

write_file("${WORK_DIR}/plan.txt" "${SCHOLARS_MATE_PLAN}")

write_file("${WORK_DIR}/mine.pgn" "another file of the user\n")
write_file("${WORK_DIR}/-omine.pgn" "${SCHOLARS_MATE_PGN}")

apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
    TIMEOUT 60
    ARGS --engine "${FAKE_ENGINE}" -omine.pgn)

read_file(mine "${WORK_DIR}/mine.pgn")
assert_equal("${mine}" "another file of the user\n" "analysing -omine.pgn must not touch mine.pgn")
assert_equal("${result}" "0" "-omine.pgn is analysed like any other file")

read_file(analysed "${WORK_DIR}/analyzed--omine.pgn")
assert_contains("${analysed}" "Qxf7#" "the game in -omine.pgn is analysed")
