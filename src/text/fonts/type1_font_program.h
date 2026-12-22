#ifndef _VANILLAPDF_CLI_TYPE1_FONT_PROGRAM_H
#define _VANILLAPDF_CLI_TYPE1_FONT_PROGRAM_H

#include "text/fonts/font_program_base.h"

#include <cstddef>
#include <optional>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief An embedded Type1 font program (/FontFile).
 *
 * LaTeX documents rely on the encoding built into it, as their fonts often have
 * neither /Encoding nor /ToUnicode.
 */
class Type1FontProgram : public FontProgramBase {
public:
    explicit Type1FontProgram(std::string_view data);

    std::optional<GlyphNames> ReadEncoding() override;

private:
    static bool IsWhitespace(char character);

    // A PostScript integer, which can have a radix as in 8#101
    static std::optional<int> ParseInteger(std::string_view token);

    std::string_view NextToken();

    // Reads the entries of the encoding array
    std::optional<GlyphNames> ReadEntries();

    // Reads the part of an entry after "dup", returning false when it is not valid
    bool ReadEntry(GlyphNames& result);

    std::string_view m_data;
    std::size_t m_position = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_TYPE1_FONT_PROGRAM_H */
