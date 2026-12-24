# wraps the CMake commands, see README.md
#
#   make                      configure and build
#   make TARGET=windows       the same with MinGW
#   make COMPILER=clang       the same with clang (linux)
#   make CMAKE_CONFIG=Debug   a debug build
#   make test, make package   run the tests, create the release archive

CMAKE_BUILD_DIR ?= build
CMAKE_CONFIG ?= Release
COMPILER ?= gcc

# more options for the configure step, e.g. CMAKE_ARGS=-DTREAT_SHADOW_AND_UNUSED_AS_ERRORS=OFF
CMAKE_ARGS ?=

C_COMPILER := gcc
CXX_COMPILER := g++

ifeq (${TARGET},windows)
# cmake reads the generator from the environment, so its name needs no quotes that every shell reads differently
export CMAKE_GENERATOR := MinGW Makefiles
else ifeq (${COMPILER},clang)
C_COMPILER := clang
CXX_COMPILER := clang++
endif

.PHONY: all test package win_config_debug win_build_debug win_config_release win_build_release clean

all:
	cmake -S . -B ${CMAKE_BUILD_DIR} -DCMAKE_BUILD_TYPE=${CMAKE_CONFIG} -DCMAKE_C_COMPILER=${C_COMPILER} -DCMAKE_CXX_COMPILER=${CXX_COMPILER} ${CMAKE_ARGS}
	cmake --build ${CMAKE_BUILD_DIR} --config ${CMAKE_CONFIG}

test:
	ctest --test-dir ${CMAKE_BUILD_DIR} -C ${CMAKE_CONFIG} --output-on-failure

package:
	cmake --build ${CMAKE_BUILD_DIR} --config ${CMAKE_CONFIG} --target package_for_release

win_config_debug:
	cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -G "MinGW Makefiles"

win_build_debug:
	cmake --build build --config Debug -- -j8

win_config_release:
	cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -G "MinGW Makefiles"

win_build_release:
	cmake --build build-release --config Release -- -j8

clean:
	cmake -E rm -rf ${CMAKE_BUILD_DIR}
