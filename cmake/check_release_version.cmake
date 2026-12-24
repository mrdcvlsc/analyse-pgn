# RELEASE_TAG=<tag> cmake -DDIST_DIR=<folder with apgn> -P check_release_version.cmake
#
# Fails when the tag of a release (v2.1.0) is not the version that apgn prints.
# The version is set by project() in CMakeLists.txt.

cmake_minimum_required(VERSION 3.28)

file(GLOB apgn "${DIST_DIR}/apgn" "${DIST_DIR}/apgn.exe")
execute_process(COMMAND ${apgn} --version OUTPUT_VARIABLE output COMMAND_ERROR_IS_FATAL ANY)

if(NOT output MATCHES "version ([0-9.]+)")
    message(FATAL_ERROR "no version in the output of apgn --version: ${output}")
endif()

set(version "${CMAKE_MATCH_1}")
string(REGEX REPLACE "^v" "" release_version "$ENV{RELEASE_TAG}")

if(NOT version STREQUAL release_version)
    message(FATAL_ERROR "the release is $ENV{RELEASE_TAG}, but apgn is version ${version}: "
        "set the version of project() in CMakeLists.txt before creating the release")
endif()
