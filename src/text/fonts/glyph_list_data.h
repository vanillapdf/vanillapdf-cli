#ifndef _VANILLAPDF_CLI_GLYPH_LIST_DATA_H
#define _VANILLAPDF_CLI_GLYPH_LIST_DATA_H

#include <cstddef>

namespace vanillapdf {
namespace cli {
namespace text {

// A glyph name and up to four code points, unused ones being zero
struct GlyphListEntry {
    const char* name;
    char16_t code_points[4];
};

// Both tables are sorted by name
extern const GlyphListEntry ADOBE_GLYPH_LIST[];
extern const std::size_t ADOBE_GLYPH_LIST_SIZE;

extern const GlyphListEntry ZAPF_DINGBATS_GLYPH_LIST[];
extern const std::size_t ZAPF_DINGBATS_GLYPH_LIST_SIZE;

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_GLYPH_LIST_DATA_H */
