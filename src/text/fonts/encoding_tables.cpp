#include "text/fonts/encoding_tables.h"
#include "text/fonts/encoding_tables_data.h"

#include <cstddef>

namespace vanillapdf {
namespace cli {
namespace text {

std::optional<BaseEncoding> EncodingTables::FindEncoding(std::string_view name) {
    if (name == "WinAnsiEncoding") {
        return BaseEncoding::WinAnsi;
    }

    if (name == "MacRomanEncoding") {
        return BaseEncoding::MacRoman;
    }

    if (name == "MacExpertEncoding") {
        return BaseEncoding::MacExpert;
    }

    if (name == "StandardEncoding") {
        return BaseEncoding::Standard;
    }

    return std::nullopt;
}

std::string_view EncodingTables::GetGlyphName(BaseEncoding encoding, std::uint8_t code) {
    const char* const* table = GetTable(encoding);
    const char* name = table[code];
    if (name == nullptr) {
        return std::string_view();
    }

    return name;
}

GlyphNames EncodingTables::GetGlyphNames(BaseEncoding encoding) {
    GlyphNames result;
    for (std::size_t i = 0; i < result.size(); i++) {
        auto code = static_cast<std::uint8_t>(i);
        result[i] = GetGlyphName(encoding, code);
    }

    return result;
}

const char* const* EncodingTables::GetTable(BaseEncoding encoding) {
    switch (encoding) {
        case BaseEncoding::WinAnsi:      return WIN_ANSI_ENCODING;
        case BaseEncoding::MacRoman:     return MAC_ROMAN_ENCODING;
        case BaseEncoding::MacExpert:    return MAC_EXPERT_ENCODING;
        case BaseEncoding::Symbol:       return SYMBOL_ENCODING;
        case BaseEncoding::ZapfDingbats: return ZAPF_DINGBATS_ENCODING;
        default:                         return STANDARD_ENCODING;
    }
}

} // text
} // cli
} // vanillapdf
