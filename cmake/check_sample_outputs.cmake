# cmake -DSAMPLE_DIR=<folder> -P check_sample_outputs.cmake
#
# Checks the files that the run_apgn_sample test wrote, and prints them.

foreach(name analyzed-first.pgn analyzed-stats-first.json)
    if(NOT EXISTS "${SAMPLE_DIR}/${name}")
        message(FATAL_ERROR "${SAMPLE_DIR}/${name} is missing")
    endif()

    file(READ "${SAMPLE_DIR}/${name}" content)
    if(content STREQUAL "")
        message(FATAL_ERROR "${SAMPLE_DIR}/${name} is empty")
    endif()

    message("=== ${name} ===\n${content}")
endforeach()
