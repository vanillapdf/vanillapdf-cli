#include "text/font_program.h"
#include "text/cff_strings_data.h"
#include "text/encoding_tables.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace vanillapdf {
namespace cli {

namespace {

// Top DICT operators. Those of two bytes start with 12.
const int OPERATOR_CHARSET = 15;
const int OPERATOR_ENCODING = 16;
const int OPERATOR_CHARSTRINGS = 17;
const int OPERATOR_CID_FONT = 1200 + 30;

// Offsets with a predefined meaning
const std::size_t CHARSET_ISO_ADOBE = 0;
const std::size_t ENCODING_STANDARD = 0;
const std::size_t LAST_PREDEFINED = 2;

const std::size_t LAST_ISO_ADOBE_STRING = 228;

GlyphNames standard_glyph_names() {
    GlyphNames result;
    for (std::size_t i = 0; i < result.size(); i++) {
        auto code = static_cast<std::uint8_t>(i);
        result[i] = encoding_glyph_name(BaseEncoding::Standard, code);
    }

    return result;
}

bool is_whitespace(char character) {
    return character == ' ' || character == '\n' || character == '\r' || character == '\t';
}

// The next token of a Type1 program. A name keeps its slash, which also starts
// a new token without white space before it.
std::string_view next_token(std::string_view data, std::size_t& position) {
    while (position < data.size() && is_whitespace(data[position])) {
        position += 1;
    }

    auto start = position;
    while (position < data.size() && !is_whitespace(data[position])
        && (position == start || data[position] != '/')) {
        position += 1;
    }

    return data.substr(start, position - start);
}

// A PostScript integer, which can have a radix as in 8#101
int to_integer(std::string_view token) {
    std::string text(token);
    auto separator = text.find('#');
    if (separator == std::string::npos) {
        return std::atoi(text.c_str());
    }

    auto radix = std::atoi(text.c_str());
    if (radix < 2 || radix > 36) {
        return -1;
    }

    auto digits = text.substr(separator + 1);
    return static_cast<int>(std::strtol(digits.c_str(), nullptr, radix));
}

// Reads big-endian numbers. Reading past the end gives zeros and marks the reader
// as failed, so that callers need only check once.
class Reader {
public:
    Reader(std::string_view data, std::size_t position) : m_data(data), m_position(position) {
    }

    std::size_t read(std::size_t size) {
        std::size_t result = 0;
        for (std::size_t i = 0; i < size; i++) {
            if (m_position >= m_data.size()) {
                m_failed = true;
                return 0;
            }

            result = (result << 8) | static_cast<std::uint8_t>(m_data[m_position]);
            m_position += 1;
        }

        return result;
    }

    std::size_t position() const {
        return m_position;
    }

    bool failed() const {
        return m_failed;
    }

private:
    std::string_view m_data;
    std::size_t m_position = 0;
    bool m_failed = false;
};

// Read an INDEX, a list of data items, and move position past it
std::optional<std::vector<std::string_view>> read_index(std::string_view data, std::size_t& position) {
    std::vector<std::string_view> result;
    Reader reader(data, position);

    auto count = reader.read(2);
    if (count == 0) {
        position = reader.position();
        return reader.failed() ? std::nullopt : std::make_optional(result);
    }

    auto offset_size = reader.read(1);
    if (offset_size < 1 || offset_size > 4) {
        return std::nullopt;
    }

    std::vector<std::size_t> offsets;
    for (std::size_t i = 0; i <= count && !reader.failed(); i++) {
        auto offset = reader.read(offset_size);
        offsets.push_back(offset);
    }

    // Offsets count from the byte before the data
    auto base = reader.position() - 1;
    if (reader.failed()) {
        return std::nullopt;
    }

    for (std::size_t i = 0; i < count; i++) {
        auto start = offsets[i];
        auto end = offsets[i + 1];
        if (start < 1 || end < start || end > data.size() - base) {
            return std::nullopt;
        }

        result.push_back(data.substr(base + start, end - start));
    }

    position = base + offsets[count];
    return result;
}

struct TopDictionary {
    std::size_t charset = CHARSET_ISO_ADOBE;
    std::size_t encoding = ENCODING_STANDARD;
    std::size_t charstrings = 0;
    bool is_cid_font = false;
};

TopDictionary read_top_dictionary(std::string_view data) {
    TopDictionary result;
    Reader reader(data, 0);

    // All values of interest are single integers
    std::size_t operand = 0;
    while (reader.position() < data.size() && !reader.failed()) {
        auto byte = reader.read(1);

        if (byte >= 32 && byte <= 246) {
            operand = byte < 139 ? 0 : byte - 139;
        } else if (byte >= 247 && byte <= 250) {
            operand = (byte - 247) * 256 + reader.read(1) + 108;
        } else if (byte >= 251 && byte <= 254) {
            // Negative, which no offset is
            reader.read(1);
            operand = 0;
        } else if (byte == 28) {
            operand = reader.read(2);
        } else if (byte == 29) {
            operand = reader.read(4);
        } else if (byte == 30) {
            // A real number, ending with a nibble of ones
            std::size_t digits = 0;
            while (!reader.failed() && (digits & 0x0F) != 0x0F) {
                digits = reader.read(1);
            }

            operand = 0;
        } else if (byte <= 21) {
            auto operator_code = static_cast<int>(byte);
            if (byte == 12) {
                operator_code = 1200 + static_cast<int>(reader.read(1));
            }

            if (operator_code == OPERATOR_CHARSET) {
                result.charset = operand;
            } else if (operator_code == OPERATOR_ENCODING) {
                result.encoding = operand;
            } else if (operator_code == OPERATOR_CHARSTRINGS) {
                result.charstrings = operand;
            } else if (operator_code == OPERATOR_CID_FONT) {
                result.is_cid_font = true;
            }

            operand = 0;
        }
    }

    return result;
}

// The string number of the name of every glyph
std::vector<std::size_t> read_charset(std::string_view data, std::size_t offset, std::size_t glyph_count) {
    // Glyph 0 is .notdef and not listed
    std::vector<std::size_t> result(1, 0);

    if (offset == CHARSET_ISO_ADOBE) {
        for (std::size_t i = 1; i < glyph_count && i <= LAST_ISO_ADOBE_STRING; i++) {
            result.push_back(i);
        }

        return result;
    }

    // The predefined expert character sets are not used by fonts for text
    if (offset <= LAST_PREDEFINED) {
        return result;
    }

    Reader reader(data, offset);
    auto format = reader.read(1);
    while (result.size() < glyph_count && !reader.failed() && format <= 2) {
        auto first = reader.read(2);
        std::size_t remaining = 0;
        if (format != 0) {
            remaining = reader.read(format);
        }

        for (std::size_t i = 0; i <= remaining && result.size() < glyph_count; i++) {
            result.push_back(first + i);
        }
    }

    return result;
}

// Find the CFF table of an OpenType font. Other data is returned unchanged.
std::string_view find_cff_table(std::string_view data) {
    if (data.substr(0, 4) != "OTTO") {
        return data;
    }

    Reader reader(data, 4);
    auto table_count = reader.read(2);

    for (std::size_t i = 0; i < table_count; i++) {
        auto record = 12 + i * 16;
        if (record + 16 > data.size()) {
            break;
        }

        if (data.substr(record, 4) == "CFF ") {
            Reader record_reader(data, record + 8);
            auto offset = record_reader.read(4);
            auto length = record_reader.read(4);
            return offset < data.size() ? data.substr(offset, length) : std::string_view();
        }
    }

    return std::string_view();
}

} // namespace

std::optional<GlyphNames> read_type1_encoding(std::string_view data) {
    auto position = data.find("/Encoding");
    if (position == std::string_view::npos) {
        return std::nullopt;
    }

    next_token(data, position);
    auto token = next_token(data, position);
    if (token == "StandardEncoding") {
        return standard_glyph_names();
    }

    // Entries such as "dup 65 /A put", ended by "readonly def" or "def". The loop that
    // fills the array with .notdef comes first and has no "dup" or "def" token.
    GlyphNames result;
    bool found = false;

    while (!token.empty() && token != "def" && token != "readonly") {
        if (token != "dup") {
            token = next_token(data, position);
            continue;
        }

        auto code_token = next_token(data, position);
        auto name = next_token(data, position);
        auto code = to_integer(code_token);
        if (code >= 0 && code < static_cast<int>(result.size()) && name.size() > 1 && name[0] == '/') {
            result[static_cast<std::size_t>(code)] = name.substr(1);
            found = true;
        }

        token = next_token(data, position);
    }

    return found ? std::make_optional(result) : std::nullopt;
}

std::optional<GlyphNames> read_cff_encoding(std::string_view data) {
    auto table = find_cff_table(data);

    // The header is followed by the indexes of names, top dictionaries and strings
    Reader header(table, 2);
    auto position = header.read(1);
    auto names = read_index(table, position);
    if (header.failed() || !names.has_value()) {
        return std::nullopt;
    }

    auto top_dictionaries = read_index(table, position);
    if (!top_dictionaries.has_value() || top_dictionaries->empty()) {
        return std::nullopt;
    }

    auto strings = read_index(table, position);
    auto top = read_top_dictionary(top_dictionaries->front());
    if (!strings.has_value() || top.is_cid_font) {
        return std::nullopt;
    }

    if (top.encoding == ENCODING_STANDARD) {
        return standard_glyph_names();
    }

    if (top.encoding <= LAST_PREDEFINED || top.charstrings == 0) {
        return std::nullopt;
    }

    Reader glyph_counter(table, top.charstrings);
    auto glyph_count = glyph_counter.read(2);
    auto charset = read_charset(table, top.charset, glyph_count);

    auto string_value = [&](std::size_t number) {
        if (number < CFF_STANDARD_STRING_COUNT) {
            return std::string(CFF_STANDARD_STRINGS[number]);
        }

        auto index = number - CFF_STANDARD_STRING_COUNT;
        return index < strings->size() ? std::string((*strings)[index]) : std::string();
    };

    GlyphNames result;
    std::size_t glyph = 1;
    auto assign_next_glyph = [&](std::size_t code) {
        if (glyph < charset.size() && code < result.size()) {
            result[code] = string_value(charset[glyph]);
        }

        glyph += 1;
    };

    Reader reader(table, top.encoding);
    auto format = reader.read(1);
    auto count = reader.read(1);

    // The high bit says that supplements follow. The rest is 0 for a list of codes,
    // or 1 for ranges of them.
    for (std::size_t i = 0; i < count && !reader.failed(); i++) {
        auto first = reader.read(1);
        std::size_t remaining = 0;
        if ((format & 0x7F) == 1) {
            remaining = reader.read(1);
        }

        for (std::size_t j = 0; j <= remaining; j++) {
            assign_next_glyph(first + j);
        }
    }

    // Further codes for glyphs that have one already
    if ((format & 0x80) != 0) {
        auto supplement_count = reader.read(1);
        for (std::size_t i = 0; i < supplement_count && !reader.failed(); i++) {
            auto code = reader.read(1);
            auto number = reader.read(2);
            result[code] = string_value(number);
        }
    }

    if (reader.failed()) {
        return std::nullopt;
    }

    return result;
}

} // cli
} // vanillapdf
