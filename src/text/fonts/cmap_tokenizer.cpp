#include "text/fonts/cmap_tokenizer.h"

#include <algorithm>

namespace vanillapdf {
namespace cli {
namespace text {

CMapTokenizer::CMapTokenizer(std::string_view data) : m_data(data) {
}

CMapToken CMapTokenizer::Next() {
    SkipWhitespaceAndComments();
    if (m_position >= m_data.size()) {
        return CMapToken();
    }

    char character = m_data[m_position];
    if (!IsDelimiter(character)) {
        return ReadRegularToken();
    }

    m_position += 1;
    return ReadDelimitedToken(character);
}

CMapToken CMapTokenizer::ReadDelimitedToken(char delimiter) {
    CMapToken token;
    switch (delimiter) {
        case '[':
            token.type = CMapToken::Type::ArrayBegin;
            break;
        case ']':
            token.type = CMapToken::Type::ArrayEnd;
            break;
        case '/':
            token.type = CMapToken::Type::Name;
            token.value = ReadRegularCharacters();
            break;
        case '(':
            token.type = CMapToken::Type::String;
            token.value = ReadLiteralString();
            break;
        case '<':
            // Two of them start a dictionary, one a hexadecimal string
            if (m_position < m_data.size() && m_data[m_position] == '<') {
                m_position += 1;
                token.type = CMapToken::Type::Operator;
                token.value = "<<";
                break;
            }

            token.type = CMapToken::Type::String;
            token.value = ReadHexadecimalString();
            break;
        default:
            token.type = CMapToken::Type::Operator;
            token.value = std::string(1, delimiter);
            break;
    }

    return token;
}

CMapToken CMapTokenizer::ReadRegularToken() {
    CMapToken token;
    token.value = ReadRegularCharacters();

    bool is_number = token.value.find_first_not_of("+-.0123456789") == std::string::npos;
    token.type = is_number ? CMapToken::Type::Number : CMapToken::Type::Operator;
    return token;
}

bool CMapTokenizer::IsWhitespace(char character) {
    return character == ' ' || character == '\n' || character == '\r' || character == '\t'
        || character == '\f' || character == '\0';
}

bool CMapTokenizer::IsDelimiter(char character) {
    return std::string_view("()<>[]{}/%").find(character) != std::string_view::npos;
}

int CMapTokenizer::GetHexadecimalValue(char digit) {
    if (digit >= '0' && digit <= '9') {
        return digit - '0';
    }

    if (digit >= 'a' && digit <= 'f') {
        return digit - 'a' + 10;
    }

    if (digit >= 'A' && digit <= 'F') {
        return digit - 'A' + 10;
    }

    return -1;
}

void CMapTokenizer::SkipWhitespaceAndComments() {
    while (m_position < m_data.size()) {
        char character = m_data[m_position];
        if (character == '%') {
            // A comment lasts until the end of the line
            auto line_end = m_data.find_first_of("\r\n", m_position);
            m_position = std::min(line_end, m_data.size());
        } else if (IsWhitespace(character)) {
            m_position += 1;
        } else {
            return;
        }
    }
}

std::string CMapTokenizer::ReadRegularCharacters() {
    auto start = m_position;
    while (m_position < m_data.size() && !IsWhitespace(m_data[m_position])
        && !IsDelimiter(m_data[m_position])) {
        m_position += 1;
    }

    return std::string(m_data.substr(start, m_position - start));
}

// Only used for the registry and ordering, so escapes are not decoded
std::string CMapTokenizer::ReadLiteralString() {
    auto start = m_position;
    std::size_t depth = 1;

    while (m_position < m_data.size()) {
        char character = m_data[m_position];
        m_position += 1;

        if (character == '\\') {
            // The escaped character cannot end the string
            m_position += 1;
        } else if (character == '(') {
            depth += 1;
        } else if (character == ')') {
            // Parentheses can be nested, and only the outermost one ends the string
            depth -= 1;
            if (depth == 0) {
                return std::string(m_data.substr(start, m_position - start - 1));
            }
        }
    }

    // The string is not terminated
    m_position = m_data.size();
    return std::string();
}

std::string CMapTokenizer::ReadHexadecimalString() {
    std::string result;
    int high_digit = -1;

    while (m_position < m_data.size()) {
        char character = m_data[m_position];
        m_position += 1;
        if (character == '>') {
            break;
        }

        // Anything but digits is ignored, which includes white space
        int value = GetHexadecimalValue(character);
        if (value < 0) {
            continue;
        }

        // Two digits make up a byte
        if (high_digit < 0) {
            high_digit = value;
        } else {
            result.push_back(static_cast<char>(high_digit * 16 + value));
            high_digit = -1;
        }
    }

    // A missing last digit counts as zero
    if (high_digit >= 0) {
        result.push_back(static_cast<char>(high_digit * 16));
    }

    return result;
}

} // text
} // cli
} // vanillapdf
