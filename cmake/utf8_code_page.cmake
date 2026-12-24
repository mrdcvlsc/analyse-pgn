# use_utf8_code_page(<target>)
#
# Windows: gives the executable a manifest that makes UTF-8 its narrow code page
# (Windows 10 1903 and later, older versions ignore it). Its command line
# arguments, and the names it opens files with, can then have any character.
# Other systems need nothing: names are plain bytes there.

set(UTF8_CODE_PAGE_DIR ${CMAKE_CURRENT_LIST_DIR}/utf8_code_page)

function(use_utf8_code_page target)
    if(WIN32)
        target_sources(${target} PRIVATE ${UTF8_CODE_PAGE_DIR}/utf8_code_page.rc)
        # where the resource compiler finds the manifest
        target_include_directories(${target} PRIVATE ${UTF8_CODE_PAGE_DIR})
    endif()
endfunction()
