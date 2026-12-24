# Bug: `make package` runs `cmake --build ... --target package`, but the
# CMake project has no "package" target (the release archive target is
# called package_for_release), so `make package` always fails.
#
# The release archive is written into the source tree by design. A
# developer's own archives there (e.g. a release they built) are copied aside
# and put back afterwards, so running the tests never deletes them.

include(${CMAKE_CURRENT_LIST_DIR}/common.cmake)

file(GLOB existing_archives "${SOURCE_DIR}/apgn-*.zip")
foreach(archive ${existing_archives})
    get_filename_component(name "${archive}" NAME)
    file(COPY_FILE "${archive}" "${WORK_DIR}/kept-${name}")
    file(REMOVE "${archive}")
endforeach()

execute_process(
    COMMAND make -C "${SOURCE_DIR}" package "CMAKE_BUILD_DIR=${BINARY_DIR}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE output
)
file(WRITE "${WORK_DIR}/make-package.log" "${output}")

# remove the archive this test made, and put the developer's archives back, before any assertion can stop the test
file(GLOB archives "${SOURCE_DIR}/apgn-*.zip")
if(archives)
    file(REMOVE ${archives})
endif()

foreach(archive ${existing_archives})
    get_filename_component(name "${archive}" NAME)
    file(COPY_FILE "${WORK_DIR}/kept-${name}" "${archive}")
endforeach()

assert_not_contains("${output}" "No rule to make target" "make package must use an existing CMake target")
assert_equal("${result}" "0" "make package should succeed")
if(NOT archives)
    fail("make package should create the apgn-<system>-<compiler>.zip release archive")
endif()
