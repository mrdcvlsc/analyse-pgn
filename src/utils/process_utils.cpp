#include "process_utils.hpp"

#if defined(_WIN32)
#include <windows.h>
#endif

boost::filesystem::path to_process_path(const std::filesystem::path &path) {
    return boost::filesystem::path(path.native());
}

std::string to_file_argument(const std::filesystem::path &path) {
    const auto text = path.string();
    return (text.rfind('-', 0) == 0) ? "./" + text : text;
}

void open_missing_standard_handles() {
#if defined(_WIN32)
    for (const DWORD target : {STD_OUTPUT_HANDLE, STD_ERROR_HANDLE}) {
        const HANDLE handle = GetStdHandle(target);

        if (handle == NULL || handle == INVALID_HANDLE_VALUE) {
            // stays open until apgn exits, as a standard handle does
            SetStdHandle(target, CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                                     OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL));
        }
    }
#endif
}
