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

std::string printable(const std::filesystem::path &path) {
    return printable(path.string());
}

void warn(const std::string &message) {
    std::cerr << "warning: " << message << '\n';
}
