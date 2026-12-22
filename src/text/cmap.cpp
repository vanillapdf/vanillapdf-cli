#include "text/cmap.h"
#include "text/glyph_list.h"
#include "utils/unicode.h"

#include <algorithm>
#include <cstdlib>

namespace vanillapdf {
namespace cli {

namespace {

const std::size_t MAXIMUM_CODE_LENGTH = 4;

enum class TokenType {
    End,
    String,
    Name,
    Number,
    ArrayBegin,
    ArrayEnd,
    Operator,
};

struct Token {
    TokenType type = TokenType::End;

    // The bytes of a string, or the text of a name, number or operator
    std::string value;
};

bool is_whitespace(char character) {
    return character == ' ' || character == '\n' || character == '\r' || character == '\t'
        || character == '\f' || character == '\0';
}

bool is_delimiter(char character) {
    return std::string_view("()<>[]{}/%").find(character) != std::string_view::npos;
}

int hexadecimal_value(char digit) {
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

// Splits a CMap, which is written in PostScript, into the tokens it consists of
class Tokenizer {
public:
    explicit Tokenizer(std::string_view data) : m_data(data) {
    }

    Token next() {
        skip_whitespace_and_comments();

        Token token;
        if (m_position >= m_data.size()) {
            return token;
        }

        char character = m_data[m_position];
        m_position += 1;

        switch (character) {
            case '[':
                token.type = TokenType::ArrayBegin;
                return token;
            case ']':
                token.type = TokenType::ArrayEnd;
                return token;
            case '/':
                token.type = TokenType::Name;
                token.value = read_regular_characters();
                return token;
            case '(':
                token.type = TokenType::String;
                token.value = read_literal_string();
                return token;
            case '<':
                if (m_position < m_data.size() && m_data[m_position] == '<') {
                    m_position += 1;
                    token.type = TokenType::Operator;
                    token.value = "<<";
                    return token;
                }

                token.type = TokenType::String;
                token.value = read_hexadecimal_string();
                return token;
            case '>':
            case ')':
            case '{':
            case '}':
                token.type = TokenType::Operator;
                token.value = std::string(1, character);
                return token;
            default:
                break;
        }

        m_position -= 1;
        token.value = read_regular_characters();
        bool is_number = token.value.find_first_not_of("+-.0123456789") == std::string::npos;
        token.type = is_number ? TokenType::Number : TokenType::Operator;
        return token;
    }

private:
    void skip_whitespace_and_comments() {
        while (m_position < m_data.size()) {
            char character = m_data[m_position];
            if (character == '%') {
                auto line_end = m_data.find_first_of("\r\n", m_position);
                m_position = std::min(line_end, m_data.size());
            } else if (is_whitespace(character)) {
                m_position += 1;
            } else {
                return;
            }
        }
    }

    std::string read_regular_characters() {
        auto start = m_position;
        while (m_position < m_data.size() && !is_whitespace(m_data[m_position])
            && !is_delimiter(m_data[m_position])) {
            m_position += 1;
        }

        return std::string(m_data.substr(start, m_position - start));
    }

    // Only used for the registry and ordering, so escapes are not decoded
    std::string read_literal_string() {
        auto start = m_position;
        int depth = 1;

        while (m_position < m_data.size()) {
            char character = m_data[m_position];
            m_position += 1;

            if (character == '\\') {
                m_position += 1;
            } else if (character == '(') {
                depth += 1;
            } else if (character == ')') {
                depth -= 1;
                if (depth == 0) {
                    return std::string(m_data.substr(start, m_position - start - 1));
                }
            }
        }

        m_position = m_data.size();
        return std::string();
    }

    std::string read_hexadecimal_string() {
        std::string result;
        int high_digit = -1;

        while (m_position < m_data.size()) {
            char character = m_data[m_position];
            m_position += 1;

            if (character == '>') {
                break;
            }

            int value = hexadecimal_value(character);
            if (value < 0) {
                continue;
            }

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

    std::string_view m_data;
    std::size_t m_position = 0;
};

std::uint32_t to_code(std::string_view bytes) {
    std::uint32_t result = 0;
    for (char byte : bytes) {
        result = (result << 8) | static_cast<std::uint8_t>(byte);
    }

    return result;
}

std::uint32_t to_unsigned(const std::string& number) {
    auto value = std::strtol(number.c_str(), nullptr, 10);
    return value < 0 ? 0 : static_cast<std::uint32_t>(value);
}

// The Unicode value of a bfchar or bfrange destination
std::u32string to_destination(const Token& token) {
    if (token.type == TokenType::Name) {
        return glyph_name_to_unicode(token.value);
    }

    // Not valid UTF-16, but written by some producers
    if (token.value.size() == 1) {
        auto byte = static_cast<std::uint8_t>(token.value[0]);
        return std::u32string(1, byte);
    }

    return decode_utf16be(token.value);
}

bool contains(std::string_view text, std::string_view value) {
    return text.find(value) != std::string_view::npos;
}

bool ends_with(std::string_view text, std::string_view suffix) {
    return text.size() >= suffix.size() && text.substr(text.size() - suffix.size()) == suffix;
}

// The range that contains the code, or nullptr. Ranges must be sorted by low.
template<typename Range>
const Range* find_range(const std::vector<Range>& ranges, std::uint32_t code) {
    auto next = std::upper_bound(ranges.begin(), ranges.end(), code,
        [](std::uint32_t value, const Range& range) { return value < range.low; });

    if (next == ranges.begin()) {
        return nullptr;
    }

    const auto& candidate = *(next - 1);
    return code <= candidate.high ? &candidate : nullptr;
}

} // namespace

class CMapParser {
public:
    explicit CMapParser(std::string_view data) : m_tokenizer(data) {
    }

    CMap parse() {
        Token previous;
        Token before_previous;

        for (;;) {
            auto token = m_tokenizer.next();
            if (token.type == TokenType::End) {
                break;
            }

            if (token.type == TokenType::Operator) {
                if (token.value == "begincodespacerange") {
                    read_codespace();
                } else if (token.value == "beginbfchar") {
                    read_unicode_characters();
                } else if (token.value == "beginbfrange") {
                    read_unicode_ranges();
                } else if (token.value == "begincidchar") {
                    read_cid_characters();
                } else if (token.value == "begincidrange") {
                    read_cid_ranges();
                } else if (token.value == "usecmap" && previous.type == TokenType::Name) {
                    use_predefined(previous.value);
                } else if (token.value == "def" && before_previous.type == TokenType::Name
                    && before_previous.value == "WMode") {
                    m_result.m_vertical = previous.value == "1";
                }
            }

            before_previous = previous;
            previous = token;
        }

        m_result.sort_ranges();
        return m_result;
    }

private:
    // Read the next string of a section, returning false at its end
    bool read_string(std::string& result) {
        auto token = m_tokenizer.next();
        if (token.type != TokenType::String) {
            return false;
        }

        result = token.value;
        return true;
    }

    void read_codespace() {
        std::string low;
        std::string high;

        while (read_string(low) && read_string(high)) {
            if (low.empty() || low.size() > MAXIMUM_CODE_LENGTH || low.size() != high.size()) {
                continue;
            }

            CMap::CodespaceRange range;
            range.length = low.size();
            range.low = to_code(low);
            range.high = to_code(high);
            m_result.m_codespace.push_back(range);
        }
    }

    void read_unicode_characters() {
        std::string source;
        while (read_string(source)) {
            auto destination = m_tokenizer.next();
            if (destination.type != TokenType::String && destination.type != TokenType::Name) {
                return;
            }

            auto code = to_code(source);
            m_result.m_unicode_characters[code] = to_destination(destination);
        }
    }

    void read_unicode_ranges() {
        std::string low;
        std::string high;

        while (read_string(low) && read_string(high)) {
            auto low_code = to_code(low);
            auto high_code = to_code(high);

            auto destination = m_tokenizer.next();
            if (destination.type == TokenType::ArrayBegin) {
                read_unicode_array(low_code, high_code);
                continue;
            }

            if (destination.type != TokenType::String && destination.type != TokenType::Name) {
                return;
            }

            CMap::UnicodeRange range;
            range.low = low_code;
            range.high = high_code;
            range.first = to_destination(destination);
            if (range.low <= range.high && !range.first.empty()) {
                m_result.m_unicode_ranges.push_back(range);
            }
        }
    }

    // One destination for each code of a range
    void read_unicode_array(std::uint32_t code, std::uint32_t last_code) {
        for (;;) {
            auto token = m_tokenizer.next();
            if (token.type != TokenType::String && token.type != TokenType::Name) {
                return;
            }

            if (code <= last_code) {
                m_result.m_unicode_characters[code] = to_destination(token);
                code += 1;
            }
        }
    }

    void read_cid_characters() {
        std::string source;
        while (read_string(source)) {
            auto destination = m_tokenizer.next();
            if (destination.type != TokenType::Number) {
                return;
            }

            auto code = to_code(source);
            m_result.m_cid_characters[code] = to_unsigned(destination.value);
        }
    }

    void read_cid_ranges() {
        std::string low;
        std::string high;

        while (read_string(low) && read_string(high)) {
            auto destination = m_tokenizer.next();
            if (destination.type != TokenType::Number) {
                return;
            }

            CMap::CidRange range;
            range.low = to_code(low);
            range.high = to_code(high);
            range.first = to_unsigned(destination.value);
            if (range.low <= range.high) {
                m_result.m_cid_ranges.push_back(range);
            }
        }
    }

    // A CMap starts with usecmap, so there is nothing to merge with yet
    void use_predefined(const std::string& name) {
        auto vertical = m_result.m_vertical;
        m_result = CMap::predefined(name);
        m_result.m_vertical = m_result.m_vertical || vertical;
    }

    Tokenizer m_tokenizer;
    CMap m_result;
};

CMap CMap::parse(std::string_view data) {
    CMapParser parser(data);
    return parser.parse();
}

CMap CMap::predefined(std::string_view name) {
    CMap result;
    result.m_vertical = name == "V" || ends_with(name, "-V");

    if (contains(name, "UCS2") || contains(name, "UTF16")) {
        result.m_utf16 = true;
        return result;
    }

    if (name == "Identity-H" || name == "Identity-V") {
        result.m_codespace = {{2, 0x0000, 0xFFFF}};
        result.m_cid_ranges = {{0x0000, 0xFFFF, 0}};
        return result;
    }

    // The legacy character sets mix one and two byte codes. Splitting them is enough
    // for fonts that have a ToUnicode map too.
    if (contains(name, "RKSJ")) {
        result.m_codespace = {
            {1, 0x00, 0x80}, {1, 0xA0, 0xDF}, {1, 0xFD, 0xFF},
            {2, 0x8140, 0x9FFC}, {2, 0xE040, 0xFCFC},
        };
    } else if (contains(name, "CNS-EUC")) {
        result.m_codespace = {{1, 0x00, 0x80}, {4, 0x8EA1A1A1, 0x8EA7FEFE}, {2, 0xA1A1, 0xFEFE}};
    } else if (contains(name, "EUC") || contains(name, "GBK") || contains(name, "B5") || contains(name, "UHC")) {
        result.m_codespace = {{1, 0x00, 0x80}, {2, 0x8140, 0xFEFE}};
    } else {
        result.m_codespace = {{2, 0x0000, 0xFFFF}};
    }

    return result;
}

CharacterCode CMap::next_code(std::string_view data, std::size_t& position) const {
    CharacterCode result;
    auto available = data.size() - position;

    if (m_utf16) {
        // Without a second byte there is no character to read
        if (available < 2) {
            position = data.size();
            return result;
        }

        auto start = position;
        result.value = static_cast<std::uint32_t>(read_utf16be_code_point(data, position));
        result.length = position - start;
        return result;
    }

    auto longest = std::min(available, MAXIMUM_CODE_LENGTH);
    for (std::size_t length = 1; length <= longest; length++) {
        auto bytes = data.substr(position, length);
        auto value = to_code(bytes);
        if (is_in_codespace(value, length)) {
            position += length;
            result.value = value;
            result.length = length;
            return result;
        }
    }

    // Not a valid code: skip as many bytes as the shortest code has. A CMap without
    // any codespace is malformed, and nearly always meant for two byte codes.
    std::size_t skipped = m_codespace.empty() ? 2 : MAXIMUM_CODE_LENGTH;
    for (const auto& range : m_codespace) {
        skipped = std::min(skipped, range.length);
    }

    skipped = std::min(skipped, available);
    auto bytes = data.substr(position, skipped);
    position += skipped;
    result.value = to_code(bytes);
    result.length = skipped;
    return result;
}

std::optional<std::u32string> CMap::find_unicode(std::uint32_t code) const {
    auto character = m_unicode_characters.find(code);
    if (character != m_unicode_characters.end()) {
        return character->second;
    }

    const auto* range = find_range(m_unicode_ranges, code);
    if (range == nullptr) {
        return std::nullopt;
    }

    auto result = range->first;
    result.back() += code - range->low;
    return result;
}

std::optional<std::uint32_t> CMap::find_cid(std::uint32_t code) const {
    auto character = m_cid_characters.find(code);
    if (character != m_cid_characters.end()) {
        return character->second;
    }

    const auto* range = find_range(m_cid_ranges, code);
    if (range == nullptr) {
        return std::nullopt;
    }

    return range->first + (code - range->low);
}

bool CMap::is_utf16() const {
    return m_utf16;
}

bool CMap::is_vertical() const {
    return m_vertical;
}

// Every byte of the code has to be within the range of the byte at its position
bool CMap::is_in_codespace(std::uint32_t value, std::size_t length) const {
    for (const auto& range : m_codespace) {
        if (range.length != length) {
            continue;
        }

        bool matches = true;
        for (std::size_t i = 0; i < length; i++) {
            auto shift = 8 * i;
            auto byte = (value >> shift) & 0xFF;
            auto low = (range.low >> shift) & 0xFF;
            auto high = (range.high >> shift) & 0xFF;
            matches = matches && byte >= low && byte <= high;
        }

        if (matches) {
            return true;
        }
    }

    return false;
}

void CMap::sort_ranges() {
    std::stable_sort(m_unicode_ranges.begin(), m_unicode_ranges.end(),
        [](const UnicodeRange& left, const UnicodeRange& right) { return left.low < right.low; });
    std::stable_sort(m_cid_ranges.begin(), m_cid_ranges.end(),
        [](const CidRange& left, const CidRange& right) { return left.low < right.low; });
}

} // cli
} // vanillapdf
