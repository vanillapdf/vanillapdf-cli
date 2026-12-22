#ifndef _VANILLAPDF_CLI_ENCODING_TABLES_H
#define _VANILLAPDF_CLI_ENCODING_TABLES_H

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

enum class BaseEncoding {
    Standard,
    WinAnsi,
    MacRoman,
    MacExpert,
    Symbol,
    ZapfDingbats,
};

/**
 * @brief Glyph names by character code, empty where the encoding is undefined.
 */
using GlyphNames = std::array<std::string, 256>;

/**
 * @brief The encodings defined by the PDF specification.
 */
class EncodingTables {
public:
    /**
     * @brief The encoding a PDF /Encoding or /BaseEncoding name stands for.
     */
    static std::optional<BaseEncoding> FindEncoding(std::string_view name);

    /**
     * @brief The glyph name of a character code, or an empty string when it is undefined.
     */
    static std::string_view GetGlyphName(BaseEncoding encoding, std::uint8_t code);

    static GlyphNames GetGlyphNames(BaseEncoding encoding);

private:
    static const char* const* GetTable(BaseEncoding encoding);
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_ENCODING_TABLES_H */
