# Bug: apgn left its temporary file for pgn-extract's messages behind when
# pgn-extract could not be started.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# a copy of apgn without its bin folder
get_filename_component(apgn_name "${APGN}" NAME)
file(COPY "${APGN}" DESTINATION "${WORK_DIR}/install")
file(MAKE_DIRECTORY "${WORK_DIR}/temp")
write_file("${WORK_DIR}/game.pgn" "${SCHOLARS_MATE_PGN}")

set(APGN "${WORK_DIR}/install/${apgn_name}")
apgn_run(result output
    ENV "TMP=${WORK_DIR}/temp" "TEMP=${WORK_DIR}/temp" "TMPDIR=${WORK_DIR}/temp"
    ARGS --engine "${FAKE_ENGINE}" game.pgn)

assert_equal("${result}" "1" "exit status when pgn-extract is missing")
assert_contains("${output}" "error: " "a missing pgn-extract is reported")

file(GLOB leftovers "${WORK_DIR}/temp/*")
assert_equal("${leftovers}" "" "no temporary file is left behind")
