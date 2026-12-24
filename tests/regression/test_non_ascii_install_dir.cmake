# Bug: get_exe_dir() returns the folder apgn is installed in as a narrow
# std::string, and the callers launch bin/pgn-extract (and the default engine)
# through that string. On Windows the conversion to a narrow code page is lossy,
# so with apgn installed in a folder whose name is outside that code page (e.g.
# a user folder with Chinese or Cyrillic characters), apgn cannot start
# pgn-extract at all.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

# a copy of apgn with its bin/pgn-extract, in a folder named with characters
# that are not in the western windows code pages
get_filename_component(apgn_dir "${APGN}" DIRECTORY)
get_filename_component(apgn_name "${APGN}" NAME)
set(install_dir "${WORK_DIR}/安装")
file(MAKE_DIRECTORY "${install_dir}/bin")
file(COPY "${APGN}" DESTINATION "${install_dir}")
file(COPY "${apgn_dir}/bin/pgn-extract" DESTINATION "${install_dir}/bin")

write_file("${install_dir}/game.pgn" "${SCHOLARS_MATE_PGN}")
write_file("${WORK_DIR}/plan.txt" [=[
0 e2e4 cp:30 cp:30
1 e7e5 cp:0 cp:0
2 f1c4 cp:30 cp:30
3 b8c6 cp:0 cp:0
4 d1h5 cp:30 cp:30
5 g8f6 cp:0 cp:0
6 h5f7 mate:1 mate:1
]=])

execute_process(
    COMMAND ${CMAKE_COMMAND} -E env FAKE_ENGINE_PLAN=${WORK_DIR}/plan.txt
        "${install_dir}/${apgn_name}" --engine "${FAKE_ENGINE}" game.pgn
    WORKING_DIRECTORY "${install_dir}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE output
    TIMEOUT 120
)
file(WRITE "${WORK_DIR}/apgn-run.log" "${output}")

assert_equal("${result}" "0" "apgn must run from a folder whose name is outside the narrow code page")
read_file(analysed "${install_dir}/analyzed-game.pgn")
assert_contains("${analysed}" "Qxf7#" "the game must be analysed and saved")
