cmake_minimum_required(VERSION 3.28)

# the version `apgn --version` shows; the release workflow checks that a release has the same one
project(apgn VERSION 2.0.8 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(BUILD_SHARED_LIBS OFF)

include(cmake/warnings_as_errors.cmake)
include(cmake/utf8_code_page.cmake)
include(FetchContent)

# apgn and everything it needs to run: its bin folder has to be next to it. the source tree is left alone, and every
# build folder (debug, release) has its own.
set(APGN_DIST_DIR ${CMAKE_BINARY_DIR}/dist)

# ---- dependencies --------------------------------------------------------------
# downloads are pinned to their content: the archive by its checksum, the git repository by its commit

set(FETCHCONTENT_QUIET OFF)
set(BOOST_INCLUDE_LIBRARIES system filesystem process asio)

FetchContent_Declare(
  Boost
  # .tar.xz rather than .7z: libarchive cannot convert the UTF-16 names stored in .7z
  # archives under a C/POSIX locale, which made configuring fail on such systems
  URL https://github.com/boostorg/boost/releases/download/boost-1.89.0/boost-1.89.0-cmake.tar.xz
  URL_HASH SHA256=67acec02d0d118b5de9eb441f5fb707b3a1cdd884be00ca24b9a73c995511f74
  # system headers: warnings inside Boost do not fail apgn's warnings-as-errors build of its own sources
  SYSTEM
)

FetchContent_MakeAvailable(Boost)

FetchContent_Declare(
  glaze
  GIT_REPOSITORY https://github.com/stephenberry/glaze.git
  GIT_TAG f6a1977fb43ab144490a5977792de92febdd7495 # v6.0.1
  SYSTEM
)

FetchContent_MakeAvailable(glaze)

add_subdirectory(${CMAKE_SOURCE_DIR}/dependencies/pgn-extract)

# ---- apgn ----------------------------------------------------------------------

# everything but the command line program itself, so that the unit tests can use it too
add_library(apgn_core STATIC
    ${CMAKE_SOURCE_DIR}/src/info/display_info.cpp
    ${CMAKE_SOURCE_DIR}/src/extract_args/extract_args.cpp
    ${CMAKE_SOURCE_DIR}/src/extract_args/flags.cpp
    ${CMAKE_SOURCE_DIR}/src/analyse_files/analyse_files.cpp
    ${CMAKE_SOURCE_DIR}/src/analyse_files/game_analyser.cpp
    ${CMAKE_SOURCE_DIR}/src/analyse_game/analyse_game.cpp
    ${CMAKE_SOURCE_DIR}/src/analyse_game/uci_engine.cpp
    ${CMAKE_SOURCE_DIR}/src/analyse_game/uci_lines.cpp
    ${CMAKE_SOURCE_DIR}/src/analyse_game/assess_move.cpp
    ${CMAKE_SOURCE_DIR}/src/analyse_game/annotate_move.cpp
    ${CMAKE_SOURCE_DIR}/src/analyse_game/analysed_pgn.cpp
    ${CMAKE_SOURCE_DIR}/src/load_games/load_games.cpp
    ${CMAKE_SOURCE_DIR}/src/load_games/parse_games.cpp
    ${CMAKE_SOURCE_DIR}/src/save_games/save_games.cpp
    ${CMAKE_SOURCE_DIR}/src/generate_stats/game_stats.cpp
    ${CMAKE_SOURCE_DIR}/src/generate_stats/tag_text.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/process_utils.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/install_paths.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/logger.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/messages.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/output_file.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/pgn_extract_log.cpp
    ${CMAKE_SOURCE_DIR}/src/utils/pawns_text.cpp
)

target_compile_features(apgn_core PUBLIC cxx_std_23)
target_compile_definitions(apgn_core PRIVATE APGN_VERSION="${PROJECT_VERSION}")
target_compile_options(apgn_core PRIVATE -mtune=generic)
target_link_libraries(apgn_core PUBLIC
    Boost::system Boost::filesystem Boost::process
    glaze::glaze
    -static -static-libgcc -static-libstdc++
)

add_executable(${PROJECT_NAME} ${CMAKE_SOURCE_DIR}/src/apgn.cpp)
target_compile_options(${PROJECT_NAME} PRIVATE -mtune=generic)
target_link_libraries(${PROJECT_NAME} PRIVATE apgn_core)
set_target_properties(${PROJECT_NAME} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${APGN_DIST_DIR})
use_utf8_code_page(${PROJECT_NAME})

# shadowed and unused names in apgn's own sources (src/) are errors; dependencies are left alone
set_warnings_as_errors(apgn_core)
set_warnings_as_errors(${PROJECT_NAME})

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_options(apgn_core PRIVATE -fno-omit-frame-pointer)
    target_compile_options(${PROJECT_NAME} PRIVATE -fno-omit-frame-pointer)
endif()

# the files that are not built: the chess engine, the sample game and the license
add_custom_target(dist_files
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different ${CMAKE_SOURCE_DIR}/bin/engines ${APGN_DIST_DIR}/bin/engines
    COMMAND ${CMAKE_COMMAND} -E make_directory ${APGN_DIST_DIR}/pgn_samples
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_SOURCE_DIR}/pgn_samples/first.pgn ${APGN_DIST_DIR}/pgn_samples
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${CMAKE_SOURCE_DIR}/LICENSE ${APGN_DIST_DIR}
    COMMENT "Copying the chess engine, the sample game and the license"
)

# apgn runs pgn-extract and the engine, so building apgn also puts them in place
add_dependencies(${PROJECT_NAME} pgn-extract dist_files)

# ---- release archive -----------------------------------------------------------

get_filename_component(CXX_COMPILER_NAME ${CMAKE_CXX_COMPILER} NAME_WE)
string(TOLOWER "apgn-${CMAKE_SYSTEM_NAME}-${CXX_COMPILER_NAME}.zip" ZIP_OUTPUT_FILE)

add_custom_target(package_for_release
    COMMAND ${CMAKE_COMMAND} -E tar cf ${CMAKE_BINARY_DIR}/${ZIP_OUTPUT_FILE} --format=zip
        bin pgn_samples LICENSE $<TARGET_FILE_NAME:${PROJECT_NAME}>
    WORKING_DIRECTORY ${APGN_DIST_DIR}
    COMMENT "Creating ${CMAKE_BINARY_DIR}/${ZIP_OUTPUT_FILE}"
)
add_dependencies(package_for_release ${PROJECT_NAME})

# ---- sample analysis -----------------------------------------------------------

enable_testing()

# the sample game is analysed in a copy inside the build directory, so the analysed pgn and the statistics it
# writes next to it (analyzed-first.pgn, analyzed-stats-first.json) do not end up in the source tree
file(COPY ${CMAKE_SOURCE_DIR}/pgn_samples/first.pgn DESTINATION ${CMAKE_BINARY_DIR}/sample)

add_test(NAME run_apgn_sample
  COMMAND $<TARGET_FILE:${PROJECT_NAME}> --player black --threads 1 ${CMAKE_BINARY_DIR}/sample/first.pgn --depth 4 --hash-size 200
)
set_tests_properties(run_apgn_sample PROPERTIES FIXTURES_SETUP sample_outputs)

add_test(NAME check_sample_outputs
  COMMAND ${CMAKE_COMMAND} -DSAMPLE_DIR=${CMAKE_BINARY_DIR}/sample -P ${CMAKE_SOURCE_DIR}/cmake/check_sample_outputs.cmake
)
set_tests_properties(check_sample_outputs PROPERTIES FIXTURES_REQUIRED sample_outputs)

# ---- regression tests --------------------------------------------------------
# Every tests/regression/test_*.cmake script becomes a CTest test labelled
# "regression"; scripts named test_posix_*.cmake are skipped on Windows.
# See tests/regression/common.cmake for the variables each script receives.

# scripted UCI engine used by the tests that need exact engine scores
add_executable(fake_engine ${CMAKE_SOURCE_DIR}/tests/regression/fake_engine.cpp)
target_compile_features(fake_engine PRIVATE cxx_std_17)
# linked like apgn, so it starts on Windows without the MinGW runtime DLLs on PATH
target_link_libraries(fake_engine PRIVATE -static -static-libgcc -static-libstdc++)

# ---- unit tests ---------------------------------------------------------------
# apgn's functions tested directly, without pgn-extract; the engine wrapper talks
# to fake_engine. Labelled "unit".

add_executable(unit_tests ${CMAKE_SOURCE_DIR}/tests/unit/unit_tests.cpp)
target_link_libraries(unit_tests PRIVATE apgn_core)

add_test(NAME unit_tests COMMAND unit_tests $<TARGET_FILE:fake_engine> ${CMAKE_SOURCE_DIR}/tests/unit/plan.txt)
set_tests_properties(unit_tests PROPERTIES LABELS unit)

file(GLOB APGN_REGRESSION_TESTS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/regression/test_*.cmake)

foreach(test_script ${APGN_REGRESSION_TESTS})
    get_filename_component(test_name ${test_script} NAME_WE)

    if(WIN32 AND test_name MATCHES "^test_posix_")
        continue()
    endif()

    add_test(NAME ${test_name}
        COMMAND ${CMAKE_COMMAND}
            -DAPGN=$<TARGET_FILE:${PROJECT_NAME}>
            -DSOURCE_DIR=${CMAKE_SOURCE_DIR}
            -DBINARY_DIR=${CMAKE_BINARY_DIR}
            -DWORK_DIR=${CMAKE_BINARY_DIR}/regression/${test_name}
            -DFAKE_ENGINE=$<TARGET_FILE:fake_engine>
            -DBOOST_SOURCE_DIR=${boost_SOURCE_DIR}
            -DGLAZE_SOURCE_DIR=${glaze_SOURCE_DIR}
            -DGENERATOR=${CMAKE_GENERATOR}
            -DC_COMPILER=${CMAKE_C_COMPILER}
            -DCXX_COMPILER=${CMAKE_CXX_COMPILER}
            -P ${test_script}
    )

    set_tests_properties(${test_name} PROPERTIES LABELS regression TIMEOUT 1200)
endforeach()
