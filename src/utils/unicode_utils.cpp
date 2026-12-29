#include "utils/unicode_utils.h"

#include <fmt/format.h>

#include <algorithm>

namespace vanillapdf {
namespace cli {

bool UnicodeUtils::IsPrivateUse(char32_t code_point) {
    return code_point >= 0xE000 && code_point <= 0xF8FF;
}

bool UnicodeUtils::IsScalarValue(char32_t code_point) {
    return code_point <= 0x10FFFF && (code_point < 0xD800 || code_point > 0xDFFF);
}

char32_t UnicodeUtils::ReadUTF16CodePoint(std::string_view data, std::size_t& position) {
    auto high_surrogate = ReadUTF16Unit(data, position);
    position += 2;

    // BMP character, no surrogate
    if (high_surrogate < 0xD800 || high_surrogate > 0xDFFF) {
        return high_surrogate;
    }

    // Unpaired low surrogate, or a high surrogate truncated at the end
    if (high_surrogate > 0xDBFF || position + 1 >= data.size()) {
        return REPLACEMENT_CHARACTER;
    }

    auto low_surrogate = ReadUTF16Unit(data, position);
    if (low_surrogate < 0xDC00 || low_surrogate > 0xDFFF) {
        return REPLACEMENT_CHARACTER;
    }

    position += 2;

    auto high_bits = static_cast<char32_t>(high_surrogate - 0xD800) << 10;
    auto low_bits = static_cast<char32_t>(low_surrogate - 0xDC00);
    return 0x10000 + (high_bits | low_bits);
}

std::u32string UnicodeUtils::DecodeUTF16(std::string_view data) {
    std::u32string result;
    std::size_t position = 0;

    while (position + 1 < data.size()) {
        auto code_point = ReadUTF16CodePoint(data, position);
        result.push_back(code_point);
    }

    return result;
}

void UnicodeUtils::AppendUTF16(char32_t code_point, std::string& output) {
    if (!IsScalarValue(code_point)) {
        code_point = REPLACEMENT_CHARACTER;
    }

    if (code_point <= 0xFFFF) {
        AppendUTF16Unit(code_point, output);
        return;
    }

    // Beyond 16 bits, a pair of surrogates holds 10 bits each
    auto offset = code_point - 0x10000;
    AppendUTF16Unit(0xD800 + (offset >> 10), output);
    AppendUTF16Unit(0xDC00 + (offset & 0x3FF), output);
}

std::optional<std::u32string> UnicodeUtils::DecodeUTF8(std::string_view text) {
    std::u32string result;
    std::size_t position = 0;

    while (position < text.size()) {
        auto remaining = text.substr(position);
        char32_t code_point = 0;
        auto length = ReadUTF8Sequence(remaining, code_point);
        if (length == 0) {
            return std::nullopt;
        }

        result.push_back(code_point);
        position += length;
    }

    return result;
}

void UnicodeUtils::AppendUTF8(char32_t code_point, std::string& output) {
    if (!IsScalarValue(code_point)) {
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

std::string UnicodeUtils::ToUTF8(std::u32string_view text) {
    std::string result;
    result.reserve(text.size());

    for (auto code_point : text) {
        AppendUTF8(code_point, result);
    }

    return result;
}

std::string UnicodeUtils::SanitizeUTF8(std::string_view text) {
    std::string result;
    std::size_t position = 0;

    while (position < text.size()) {
        auto length = GetUTF8SequenceLength(text.substr(position));
        if (length == 0) {
            AppendUTF8(REPLACEMENT_CHARACTER, result);
            position += 1;
            continue;
        }

        result += text.substr(position, length);
        position += length;
    }

    return result;
}

std::string UnicodeUtils::EscapeControlCharacters(std::string_view text) {
    std::string result;
    std::size_t position = 0;

    while (position < text.size()) {
        // An invalid byte is escaped on its own
        auto remaining = text.substr(position);
        auto valid_length = GetUTF8SequenceLength(remaining);
        auto length = std::max<std::size_t>(valid_length, 1);
        auto sequence = remaining.substr(0, length);
        position += length;

        if (valid_length != 0 && !IsControlSequence(sequence)) {
            result += sequence;
            continue;
        }

        for (auto character : sequence) {
            auto byte = static_cast<std::uint8_t>(character);
            result += fmt::format("\\x{:02X}", byte);
        }
    }

    return result;
}

std::u32string UnicodeUtils::ExpandLigatures(std::u32string_view text) {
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

std::uint16_t UnicodeUtils::ReadUTF16Unit(std::string_view data, std::size_t position) {
    auto high_byte = static_cast<std::uint8_t>(data[position]);
    auto low_byte = static_cast<std::uint8_t>(data[position + 1]);
    return static_cast<std::uint16_t>((high_byte << 8) | low_byte);
}

void UnicodeUtils::AppendUTF16Unit(char32_t unit, std::string& output) {
    output.push_back(static_cast<char>((unit >> 8) & 0xFF));
    output.push_back(static_cast<char>(unit & 0xFF));
}

bool UnicodeUtils::IsControlSequence(std::string_view sequence) {
    auto first = static_cast<std::uint8_t>(sequence[0]);
    if (sequence.size() == 1) {
        return first < 0x20 || first == 0x7F;
    }

    // U+0080 to U+009F are C2 80 to C2 9F
    auto second = static_cast<std::uint8_t>(sequence[1]);
    return first == 0xC2 && second < 0xA0;
}

std::size_t UnicodeUtils::GetUTF8SequenceLength(std::string_view text) {
    char32_t code_point = 0;
    return ReadUTF8Sequence(text, code_point);
}

std::size_t UnicodeUtils::ReadUTF8Sequence(std::string_view text, char32_t& code_point) {
    auto lead = static_cast<std::uint8_t>(text[0]);
    if (lead < 0x80) {
        code_point = lead;
        return 1;
    }

    std::size_t length = 0;
    char32_t minimum = 0;
    if ((lead & 0xE0) == 0xC0) {
        length = 2;
        code_point = lead & 0x1F;
        minimum = 0x80;
    } else if ((lead & 0xF0) == 0xE0) {
        length = 3;
        code_point = lead & 0x0F;
        minimum = 0x800;
    } else if ((lead & 0xF8) == 0xF0) {
        length = 4;
        code_point = lead & 0x07;
        minimum = 0x10000;
    }

    if (length == 0 || length > text.size()) {
        return 0;
    }

    for (std::size_t i = 1; i < length; i++) {
        auto continuation = static_cast<std::uint8_t>(text[i]);
        if ((continuation & 0xC0) != 0x80) {
            return 0;
        }

        code_point = (code_point << 6) | (continuation & 0x3F);
    }

    // Overlong forms, surrogates and values beyond Unicode
    if (code_point < minimum || !IsScalarValue(code_point)) {
        return 0;
    }

    return length;
}

} // cli
} // vanillapdf
