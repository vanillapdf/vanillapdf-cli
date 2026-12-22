#include "utils/unicode.h"

#include <cstdint>

namespace vanillapdf {
namespace cli {

namespace {

const char32_t FIRST_LIGATURE = 0xFB00;
const char32_t LAST_LIGATURE = 0xFB06;

const char32_t* const LIGATURE_LETTERS[] = {
    U"ff", U"fi", U"fl", U"ffi", U"ffl", U"st", U"st",
};

std::uint16_t read_utf16be_unit(std::string_view data, std::size_t position) {
    auto high_byte = static_cast<std::uint8_t>(data[position]);
    auto low_byte = static_cast<std::uint8_t>(data[position + 1]);
    return static_cast<std::uint16_t>((high_byte << 8) | low_byte);
}

} // namespace

char32_t read_utf16be_code_point(std::string_view data, std::size_t& position) {
    auto high_surrogate = read_utf16be_unit(data, position);
    position += 2;

    // BMP character, no surrogate
    if (high_surrogate < 0xD800 || high_surrogate > 0xDFFF) {
        return high_surrogate;
    }

    // Unpaired low surrogate, or a high surrogate truncated at the end
    if (high_surrogate > 0xDBFF || position + 1 >= data.size()) {
        return REPLACEMENT_CHARACTER;
    }

    auto low_surrogate = read_utf16be_unit(data, position);
    if (low_surrogate < 0xDC00 || low_surrogate > 0xDFFF) {
        return REPLACEMENT_CHARACTER;
    }

    position += 2;

    auto high_bits = static_cast<char32_t>(high_surrogate - 0xD800) << 10;
    auto low_bits = static_cast<char32_t>(low_surrogate - 0xDC00);
    return 0x10000 + (high_bits | low_bits);
}

std::u32string decode_utf16be(std::string_view data) {
    std::u32string result;
    std::size_t position = 0;

    while (position + 1 < data.size()) {
        auto code_point = read_utf16be_code_point(data, position);
        result.push_back(code_point);
    }

    return result;
}

void append_utf8(char32_t code_point, std::string& output) {
    bool is_surrogate = code_point >= 0xD800 && code_point <= 0xDFFF;
    if (is_surrogate || code_point > 0x10FFFF) {
        code_point = REPLACEMENT_CHARACTER;
    }

    if (code_point <= 0x7F) {
        output.push_back(static_cast<char>(code_point));
    } else if (code_point <= 0x7FF) {
        output.push_back(static_cast<char>(0xC0 | (code_point >> 6)));
        output.push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
    } else if (code_point <= 0xFFFF) {
        output.push_back(static_cast<char>(0xE0 | (code_point >> 12)));
        output.push_back(static_cast<char>(0x80 | ((code_point >> 6) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
    } else {
        output.push_back(static_cast<char>(0xF0 | (code_point >> 18)));
        output.push_back(static_cast<char>(0x80 | ((code_point >> 12) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | ((code_point >> 6) & 0x3F)));
        output.push_back(static_cast<char>(0x80 | (code_point & 0x3F)));
    }
}

std::string to_utf8(std::u32string_view text) {
    std::string result;
    result.reserve(text.size());

    for (auto code_point : text) {
        append_utf8(code_point, result);
    }

    return result;
}

std::u32string expand_ligatures(std::u32string_view text) {
    std::u32string result;

    for (auto code_point : text) {
        if (code_point >= FIRST_LIGATURE && code_point <= LAST_LIGATURE) {
            result += LIGATURE_LETTERS[code_point - FIRST_LIGATURE];
        } else {
            result.push_back(code_point);
        }
    }

    return result;
}

} // cli
} // vanillapdf
