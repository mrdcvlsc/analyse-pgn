#include "install_paths.hpp"
#include "logger.hpp"

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <string>

#if defined(__linux__)
#include <linux/limits.h>
#include <unistd.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#elif defined(_WIN32)
#include <windows.h>
#endif

#if defined(_WIN32)
static const char *const EXE_SUFFIX = ".exe";
#else
static const char *const EXE_SUFFIX = "";
#endif

std::filesystem::path pgn_extract_path() {
    return get_exe_dir() / "bin" / "pgn-extract" / (std::string("pgn-extract") + EXE_SUFFIX);
}

std::filesystem::path default_engine_path() {
    return get_exe_dir() / "bin" / "engines" / (std::string("stockfish") + EXE_SUFFIX);
}

std::filesystem::path get_exe_dir() {
    std::filesystem::path exe_path;

#if defined(__linux__)
    char result[PATH_MAX];
    const ssize_t count = readlink("/proc/self/exe", result, PATH_MAX - 1);

    // -1 when /proc is not available (e.g. some containers): result must not be indexed with it
    if (count == -1) {
        throw std::runtime_error("cannot determine the folder apgn is in: reading /proc/self/exe failed");
    }

    result[count] = '\0';
    exe_path      = result;

#elif defined(__APPLE__)
    // the first call only reports the size the path needs
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);

    std::string result(size, '\0');
    if (_NSGetExecutablePath(result.data(), &size) != 0) {
        throw std::runtime_error("cannot determine the folder apgn is in: _NSGetExecutablePath failed");
    }

    result.resize(std::strlen(result.c_str()));
    exe_path = result;

#elif defined(_WIN32)
    // GetModuleFileNameW truncates a path that does not fit and then returns the full buffer size, so the buffer
    // grows until the path fits
    std::wstring wpath(MAX_PATH, L'\0');

    while (true) {
        const DWORD length = GetModuleFileNameW(NULL, wpath.data(), static_cast<DWORD>(wpath.size()));

        if (length == 0) {
            throw std::runtime_error("cannot determine the folder apgn is in: GetModuleFileNameW failed");
        }

        if (length < wpath.size()) {
            wpath.resize(length);
            break;
        }

        wpath.resize(wpath.size() * 2);
    }

    exe_path = wpath;

#else
    throw std::runtime_error("cannot determine the folder apgn is in: this platform is not supported");
#endif

    DEBUG_LOG("get_exe_dir() return -> " + exe_path.parent_path().string());
    return exe_path.parent_path();
}
