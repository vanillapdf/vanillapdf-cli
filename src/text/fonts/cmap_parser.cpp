#include "text/fonts/cmap_parser.h"
#include "text/fonts/cmap_tokenizer.h"
#include "text/fonts/glyph_list.h"
#include "text/fonts/predefined_cmaps.h"
#include "utils/math_utils.h"
#include "utils/number_utils.h"
#include "utils/unicode_utils.h"

namespace vanillapdf {
namespace cli {
namespace text {

CMap CMapParser::Parse(std::string_view data) {
    CMapTokenizer tokenizer(data);
    CMapParser parser(tokenizer);
    return parser.Parse();
}

CMapParser::CMapParser(CMapTokenizerBase& tokenizer) : m_tokenizer(tokenizer) {
}

CMap CMapParser::Parse() {
    CMapToken previous;
    CMapToken before_previous;
    auto token = m_tokenizer.Next();

    // PostScript operators follow their operands, so remember the last two tokens
    while (token.type != CMapToken::Type::End) {
        if (token.type == CMapToken::Type::Operator) {
            ProcessOperator(token.value, previous, before_previous);
        }

        before_previous = previous;
        previous = token;
        token = m_tokenizer.Next();
    }

    return m_result;
}

void CMapParser::ProcessOperator(const std::string& name, const CMapToken& previous,
    const CMapToken& before_previous) {
    if (name == "begincodespacerange") {
        ReadCodespaceRanges();
    } else if (name == "beginbfchar") {
        ReadUnicodeCharacters();
    } else if (name == "beginbfrange") {
        ReadUnicodeRanges();
    } else if (name == "begincidchar") {
        ReadCIDCharacters();
    } else if (name == "begincidrange") {
        ReadCIDRanges();
    } else if (name == "usecmap" && previous.type == CMapToken::Type::Name) {
        // /Name usecmap
        UsePredefined(previous.value);
    } else if (name == "def" && before_previous.type == CMapToken::Type::Name
        && before_previous.value == "WMode") {
        // /WMode 1 def
        m_result.SetVertical(previous.value == "1");
    }
}

bool CMapParser::IsDestination(const CMapToken& token) {
    return token.type == CMapToken::Type::String || token.type == CMapToken::Type::Name;
}

std::u32string CMapParser::ToUnicode(const CMapToken& destination) {
    // Characters can be given as glyph names
    if (destination.type == CMapToken::Type::Name) {
        return GlyphList::ToUnicode(destination.value);
    }

    // Not valid UTF-16, but written by some producers
    if (destination.value.size() == 1) {
        auto byte = static_cast<std::uint8_t>(destination.value[0]);
        return std::u32string(1, byte);
    }

    return UnicodeUtils::DecodeUTF16(destination.value);
}

std::optional<std::uint32_t> CMapParser::ToCID(const CMapToken& destination) {
    auto number = NumberUtils::ParseLeadingInteger(destination.value);
    if (!number.has_value() || number.value() < 0) {
        return std::nullopt;
    }

    return static_cast<std::uint32_t>(number.value());
}

bool CMapParser::ReadString(std::string& result) {
    auto token = m_tokenizer.Next();
    if (token.type != CMapToken::Type::String) {
        return false;
    }

    result = token.value;
    return true;
}

// <low> <high>
void CMapParser::ReadCodespaceRanges() {
    std::string low_bytes;
    std::string high_bytes;

    while (ReadString(low_bytes) && ReadString(high_bytes)) {
        auto low = CharacterCode::FromBytes(low_bytes);
        auto high = CharacterCode::FromBytes(high_bytes);
        if (low.has_value() && high.has_value()) {
            m_result.GetCodespace().AddRange(low.value(), high.value());
        }
    }
}

// <code> <text>
void CMapParser::ReadUnicodeCharacters() {
    std::string code_bytes;

    while (ReadString(code_bytes)) {
        auto destination = m_tokenizer.Next();
        if (!IsDestination(destination)) {
            return;
        }

        auto code = CharacterCode::FromBytes(code_bytes);
        if (code.has_value()) {
            auto text = ToUnicode(destination);
            m_result.GetUnicodeMap().AddCharacter(code->value, text);
        }
    }
}

// <low> <high> <text of low>, or <low> <high> [<text of low> ... <text of high>]
void CMapParser::ReadUnicodeRanges() {
    std::string low_bytes;
    std::string high_bytes;

    while (ReadString(low_bytes) && ReadString(high_bytes)) {
        auto low = CharacterCode::FromBytes(low_bytes);
        auto high = CharacterCode::FromBytes(high_bytes);
        bool is_valid = low.has_value() && high.has_value();

        // The destination has to be read in any case, to get to the next range
        auto destination = m_tokenizer.Next();
        if (destination.type == CMapToken::Type::ArrayBegin) {
            auto first_code = is_valid ? low->value : 1;
            auto last_code = is_valid ? high->value : 0;
            ReadUnicodeArray(first_code, last_code);
            continue;
        }

        if (!IsDestination(destination)) {
            return;
        }

        if (is_valid) {
            auto text = ToUnicode(destination);
            m_result.GetUnicodeMap().AddRange(low->value, high->value, text);
        }
    }
}

void CMapParser::ReadUnicodeArray(std::uint32_t code, std::uint32_t last_code) {
    std::optional<std::uint32_t> next_code = code;
    auto token = m_tokenizer.Next();

    while (IsDestination(token)) {
        // Texts beyond the end of the range are read, but belong to no code
        if (next_code.has_value() && next_code.value() <= last_code) {
            auto text = ToUnicode(token);
            m_result.GetUnicodeMap().AddCharacter(next_code.value(), text);
            next_code = MathUtils::SafeAdd<std::uint32_t>(next_code.value(), 1);
        }

        token = m_tokenizer.Next();
    }
}

// <code> cid
void CMapParser::ReadCIDCharacters() {
    std::string code_bytes;

    while (ReadString(code_bytes)) {
        auto destination = m_tokenizer.Next();
        if (destination.type != CMapToken::Type::Number) {
            return;
        }

        auto code = CharacterCode::FromBytes(code_bytes);
        auto cid = ToCID(destination);
        if (code.has_value() && cid.has_value()) {
            m_result.GetCIDMap().AddCharacter(code->value, cid.value());
        }
    }
}

// <low> <high> cid of low
void CMapParser::ReadCIDRanges() {
    std::string low_bytes;
    std::string high_bytes;

    while (ReadString(low_bytes) && ReadString(high_bytes)) {
        auto destination = m_tokenizer.Next();
        if (destination.type != CMapToken::Type::Number) {
            return;
        }

        auto low = CharacterCode::FromBytes(low_bytes);
        auto high = CharacterCode::FromBytes(high_bytes);
        auto first_cid = ToCID(destination);
        if (low.has_value() && high.has_value() && first_cid.has_value()) {
            m_result.GetCIDMap().AddRange(low->value, high->value, first_cid.value());
        }
    }
}

// A CMap starts with usecmap, so there is nothing to merge with yet but the writing
// mode, which can be defined before it
void CMapParser::UsePredefined(const std::string& name) {
    bool is_vertical = m_result.IsVertical();
    m_result = PredefinedCMaps::Create(name);
    m_result.SetVertical(m_result.IsVertical() || is_vertical);
}

} // text
} // cli
} // vanillapdf
