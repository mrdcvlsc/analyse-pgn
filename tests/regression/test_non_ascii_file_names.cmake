# Bug: on Windows apgn refused a pgn file whose name has a character outside
# ASCII ("Cannot convert character sequence"): programs get their arguments in
# the system's narrow code page there, and the C++ library reads them as UTF-8.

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

# a letter of the western windows code pages, and characters that are in none of them
foreach(name "José" "棋局")
    write_file("${WORK_DIR}/${name}/${name}.pgn" "${SCHOLARS_MATE_PGN}")

    apgn_run(result output
        ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
        ARGS --engine "${FAKE_ENGINE}" "${name}/${name}.pgn")
    assert_equal("${result}" "0" "apgn analyses ${name}.pgn")

    read_file(analysed "${WORK_DIR}/${name}/analyzed-${name}.pgn")
    assert_contains("${analysed}" "Qxf7#" "the game in ${name}.pgn is analysed and saved")
    assert_exists("${WORK_DIR}/${name}/analyzed-stats-${name}.json" "the statistics of ${name}.pgn are written")
endforeach()

# an engine in such a folder
get_filename_component(engine_name "${FAKE_ENGINE}" NAME)
file(COPY "${FAKE_ENGINE}" DESTINATION "${WORK_DIR}/棋局")
write_file("${WORK_DIR}/game.pgn" "${SCHOLARS_MATE_PGN}")
apgn_run(result output
    ENV FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
    ARGS --engine "棋局/${engine_name}" game.pgn)
assert_equal("${result}" "0" "apgn starts an engine in a folder with a non-ASCII name")
