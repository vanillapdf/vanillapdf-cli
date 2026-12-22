#include "text/fonts/type1_font_program.h"
#include "utils/number_utils.h"

namespace vanillapdf {
namespace cli {
namespace text {

Type1FontProgram::Type1FontProgram(std::string_view data) : m_data(data) {
}

std::optional<GlyphNames> Type1FontProgram::ReadEncoding() {
    m_position = m_data.find("/Encoding");
    if (m_position == std::string_view::npos) {
        return std::nullopt;
    }

    // Skip the key itself
    NextToken();

    // The value is either a name or an array
    auto value_position = m_position;
    auto value = NextToken();
    if (value == "StandardEncoding") {
        return EncodingTables::GetGlyphNames(BaseEncoding::Standard);
    }

    m_position = value_position;
    return ReadEntries();
}

// Entries such as "dup 65 /A put", ended by "readonly def" or "def". The loop that
// fills the array with .notdef comes first and has no "dup" or "def" token.
std::optional<GlyphNames> Type1FontProgram::ReadEntries() {
    GlyphNames result;
    bool has_entries = false;
    auto token = NextToken();

    while (!token.empty() && token != "def" && token != "readonly") {
        if (token == "dup" && ReadEntry(result)) {
            has_entries = true;
        }

        token = NextToken();
    }

    if (!has_entries) {
        return std::nullopt;
    }

    return result;
}

bool Type1FontProgram::ReadEntry(GlyphNames& result) {
    auto code_token = NextToken();
    auto name = NextToken();

    auto code = ParseInteger(code_token);
    if (!code.has_value() || code.value() < 0) {
        return false;
    }

    auto index = static_cast<std::size_t>(code.value());
    if (result.size() <= index || name.size() < 2 || name[0] != '/') {
        return false;
    }

    result[index] = name.substr(1);
    return true;
}

bool Type1FontProgram::IsWhitespace(char character) {
    return character == ' ' || character == '\n' || character == '\r' || character == '\t';
}

std::optional<int> Type1FontProgram::ParseInteger(std::string_view token) {
    auto separator = token.find('#');
    if (separator == std::string_view::npos) {
        return NumberUtils::ParseLeadingInteger(token);
    }

    auto radix = NumberUtils::ParseLeadingInteger(token);
    if (!radix.has_value()) {
        return std::nullopt;
    }

    auto digits = token.substr(separator + 1);
    return NumberUtils::ParseLeadingInteger(digits, radix.value());
}

// A name keeps its slash, which also starts a new token without white space before it
std::string_view Type1FontProgram::NextToken() {
    while (m_position < m_data.size() && IsWhitespace(m_data[m_position])) {
        m_position += 1;
    }

    auto start = m_position;
    while (m_position < m_data.size() && !IsWhitespace(m_data[m_position])
        && (m_position == start || m_data[m_position] != '/')) {
        m_position += 1;
    }

    return m_data.substr(start, m_position - start);
}

} // text
} // cli
} // vanillapdf
