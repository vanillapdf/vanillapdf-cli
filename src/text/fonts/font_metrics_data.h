#ifndef _VANILLAPDF_CLI_FONT_METRICS_DATA_H
#define _VANILLAPDF_CLI_FONT_METRICS_DATA_H

#include <cstddef>

namespace vanillapdf {
namespace cli {
namespace text {

constexpr std::size_t LATIN_FONT_COUNT = 7;

struct GlyphWidth {
    const char* name;
    unsigned short width;
};

// The widths of one glyph in the Latin fonts, in the order of StandardFont
struct LatinGlyphWidths {
    const char* name;
    unsigned short widths[LATIN_FONT_COUNT];
};

// All tables are sorted by name. Widths are in 1/1000 of the font size.
extern const LatinGlyphWidths LATIN_GLYPH_WIDTHS[];
extern const std::size_t LATIN_GLYPH_WIDTHS_SIZE;

extern const GlyphWidth SYMBOL_GLYPH_WIDTHS[];
extern const std::size_t SYMBOL_GLYPH_WIDTHS_SIZE;

extern const GlyphWidth ZAPF_DINGBATS_GLYPH_WIDTHS[];
extern const std::size_t ZAPF_DINGBATS_GLYPH_WIDTHS_SIZE;

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_FONT_METRICS_DATA_H */
