# written by the run_apgn_sample test, which analyses a copy of pgn_samples/first.pgn in the build directory
set(files
  build/sample/analyzed-first.pgn
  build/sample/analyzed-stats-first.json
)

set(missing)
foreach(f ${files})
  if(NOT EXISTS "${f}")
    list(APPEND missing "${f}")
  else()
    file(SIZE "${f}" size)
    if(size EQUAL 0)
      list(APPEND missing "${f} (empty)")
    endif()
  endif()
endforeach()

if(missing)
  message(FATAL_ERROR "One or more files are missing or empty: ${missing}")
else()
  message(STATUS "All expected sample analysis files present and non-empty")
endif()