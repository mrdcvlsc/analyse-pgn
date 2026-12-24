# The README shows the --help menu: this test fails when one of them changes
# without the other. To update the README, copy the flags from `apgn --help`.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

apgn_run(result output ARGS --help)
assert_equal("${result}" "0" "apgn --help should succeed")

# from the first flag to the examples
string(FIND "${output}" "--engine [PATH]" flags_start)
string(FIND "${output}" "\nExamples:" flags_end)
math(EXPR flags_length "${flags_end} - ${flags_start}")
string(SUBSTRING "${output}" ${flags_start} ${flags_length} flags)
string(STRIP "${flags}" flags)

read_file(readme "${SOURCE_DIR}/README.md")
assert_contains("${readme}" "${flags}" "README.md must show the flags of apgn --help")
