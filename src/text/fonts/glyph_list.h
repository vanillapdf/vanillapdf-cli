#ifndef _VANILLAPDF_CLI_GLYPH_LIST_H
#define _VANILLAPDF_CLI_GLYPH_LIST_H

#include "text/fonts/glyph_list_data.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Which list a glyph name is looked up in.
 *
 * The Zapf Dingbats names ("a12") are too generic to be tried for any other font.
 */
enum class GlyphNameSet {
    Standard,
    ZapfDingbats,
};

/**
 * @brief Converts glyph names to Unicode, following the Adobe Glyph List specification.
 */
class GlyphList {
public:
    // Real names stand for a few characters. Longer text is cut off, as every use of
    // the glyph would repeat it.
    static constexpr std::size_t MAXIMUM_TEXT_LENGTH = 256;

    /**
     * @brief The text a glyph name stands for, or an empty string when it has no known meaning.
     *
     * Suffixes after a period are dropped, names joined with underscores are
     * ligatures, and uniXXXX / uXXXXXX name the code points directly.
     *
     * The glyph list assigns some names (small capitals, old style digits, bracket
     * pieces) to the private use area; those map to their regular equivalents.
     */
    static std::u32string ToUnicode(std::string_view name, GlyphNameSet name_set = GlyphNameSet::Standard);

private:
    struct Replacement {
        std::string_view name;
        char32_t code_point;
    };

    // Names the glyph list maps to the private use area, but which have a standard
    // code point as well
    static const Replacement PRIVATE_USE_REPLACEMENTS[];

    static constexpr std::string_view STYLE_SUFFIXES[] = {
        "small", "oldstyle", "superior", "inferior",
    };

    // The part of a name between underscores
    static std::u32string ComponentToUnicode(std::string_view name, GlyphNameSet name_set);

    static std::u32string FindGlyph(const GlyphListEntry* table, std::size_t size, std::string_view name);
    static std::u32string FindAdobeGlyph(std::string_view name);
    static std::u32string FindReplacement(std::string_view name);

    // Names of the form uniXXXX, uniXXXXYYYY... and uXXXX to uXXXXXX
    static std::u32string ParseUnicodeName(std::string_view name);

    // Returns false when the digits are not a valid code point
    static bool ParseCodePoint(std::string_view digits, char32_t& result);
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_GLYPH_LIST_H */
