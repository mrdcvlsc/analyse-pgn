#include "messages.hpp"

#include <cstddef>
#include <iostream>

std::string printable(const std::string &text) {
    std::string result;
    result.reserve(text.size());

    for (std::size_t i = 0; i < text.size(); i++) {
        const auto byte      = static_cast<unsigned char>(text[i]);
        const auto next_byte = (i + 1 < text.size()) ? static_cast<unsigned char>(text[i + 1]) : 0;

        if ((byte < 0x20 && byte != '\t') || byte == 0x7f) {
            result += '?';
        } else if (byte == 0xc2 && next_byte >= 0x80 && next_byte < 0xa0) {
            // U+0080 to U+009F in UTF-8: control characters too, U+009B starts a sequence like escape [ does
            result += '?';
            i++;
        } else {
            result += text[i];
        }
    }

    return result;
}

std::string printable_lines(const std::string &text) {
    std::string result;
    std::size_t line_start = 0;

    while (true) {
        const auto line_end = text.find('\n', line_start);
        auto line           = text.substr(line_start, line_end - line_start);

        if (line_end != std::string::npos && line.ends_with('\r')) {
            line.pop_back(); // windows ends a line with \r\n
        }

        result += printable(line);

        if (line_end == std::string::npos) {
            return result;
        }

        result += '\n';
        line_start = line_end + 1;
    }
}

std::string printable(const std::filesystem::path &path) {
    return printable(path.string());
}

void warn(const std::string &message) {
    std::cerr << "warning: " << message << '\n';
}
