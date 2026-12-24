# set_warnings_as_errors(<target>)
#
# Makes shadowed and unused names errors in the C++ sources of a target.
# -DTREAT_SHADOW_AND_UNUSED_AS_ERRORS=OFF turns it off, for example for a new
# compiler that warns about more.

option(TREAT_SHADOW_AND_UNUSED_AS_ERRORS "Treat shadow/unused warnings as errors" ON)

function(set_warnings_as_errors target)
    if(NOT TREAT_SHADOW_AND_UNUSED_AS_ERRORS)
        return()
    endif()

    if(MSVC)
        # a local, parameter or member that hides another name, and unreferenced locals
        set(flags /we4456 /we4457 /we4458 /we4101 /we4189)
    else()
        set(flags -Wshadow -Wunused -Werror=shadow -Werror=unused)
    endif()

    # not for the resource files a target can have on Windows
    target_compile_options(${target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:${flags}>")
endfunction()
