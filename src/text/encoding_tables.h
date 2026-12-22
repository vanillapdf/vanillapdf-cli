#ifndef _VANILLAPDF_CLI_ENCODING_TABLES_H
#define _VANILLAPDF_CLI_ENCODING_TABLES_H

#include <cstdint>
#include <optional>
#include <string_view>

namespace vanillapdf {
namespace cli {

enum class BaseEncoding {
    Standard,
    WinAnsi,
    MacRoman,
    MacExpert,
    Symbol,
    ZapfDingbats,
};

// The encoding a PDF /Encoding or /BaseEncoding name stands for
std::optional<BaseEncoding> find_base_encoding(std::string_view name);

// The glyph name of a character code, or an empty string when it is undefined
std::string_view encoding_glyph_name(BaseEncoding encoding, std::uint8_t code);

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_ENCODING_TABLES_H */
