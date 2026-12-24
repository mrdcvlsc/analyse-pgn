#include "tag_text.hpp"

#include <cstddef>

namespace {

// how many bytes the UTF-8 character that starts with `first` has, 0 when no character starts with it
std::size_t utf8_length(unsigned char first) {
    if (first < 0x80) {
        return 1;
    } else if (first >= 0xc2 && first < 0xe0) {
        return 2;
    } else if (first >= 0xe0 && first < 0xf0) {
        return 3;
    } else if (first >= 0xf0 && first < 0xf5) {
        return 4;
    }

    return 0;
}

bool is_utf8(const std::string &text) {
    for (std::size_t i = 0; i < text.size();) {
        const auto length = utf8_length(static_cast<unsigned char>(text[i]));

        if (length == 0 || i + length > text.size()) {
            return false;
        }

        for (std::size_t k = 1; k < length; k++) {
            if ((static_cast<unsigned char>(text[i + k]) & 0xc0) != 0x80) {
                return false;
            }
        }

        i += length;
    }

    return true;
}

// every Latin-1 byte is the unicode character with the same number
std::string latin1_to_utf8(const std::string &text) {
    std::string utf8;

    for (const char character : text) {
        const auto byte = static_cast<unsigned char>(character);

        if (byte < 0x80) {
            utf8 += character;
        } else {
            utf8 += static_cast<char>(0xc0 | (byte >> 6));
            utf8 += static_cast<char>(0x80 | (byte & 0x3f));
        }
    }

    return utf8;
}

} // namespace

std::string tag_text(const std::string &pgn_value) {
    std::string text;

    for (std::size_t i = 0; i < pgn_value.size(); i++) {
        const bool escaped = pgn_value[i] == '\\' && i + 1 < pgn_value.size() &&
                             (pgn_value[i + 1] == '"' || pgn_value[i + 1] == '\\');

        if (escaped) {
            i++;
        }

        text += pgn_value[i];
    }

    return is_utf8(text) ? text : latin1_to_utf8(text);
}
