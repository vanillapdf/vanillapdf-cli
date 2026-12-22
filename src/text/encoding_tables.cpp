#include "text/encoding_tables.h"
#include "text/encoding_tables_data.h"

namespace vanillapdf {
namespace cli {

namespace {

const char* const* encoding_table(BaseEncoding encoding) {
    switch (encoding) {
        case BaseEncoding::WinAnsi:      return WIN_ANSI_ENCODING;
        case BaseEncoding::MacRoman:     return MAC_ROMAN_ENCODING;
        case BaseEncoding::MacExpert:    return MAC_EXPERT_ENCODING;
        case BaseEncoding::Symbol:       return SYMBOL_ENCODING;
        case BaseEncoding::ZapfDingbats: return ZAPF_DINGBATS_ENCODING;
        default:                         return STANDARD_ENCODING;
    }
}

} // namespace

std::optional<BaseEncoding> find_base_encoding(std::string_view name) {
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

std::string_view encoding_glyph_name(BaseEncoding encoding, std::uint8_t code) {
    const char* const* table = encoding_table(encoding);
    const char* name = table[code];
    if (name == nullptr) {
        return std::string_view();
    }

    return name;
}

} // cli
} // vanillapdf
