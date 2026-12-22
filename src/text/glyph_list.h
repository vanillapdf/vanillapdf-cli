#ifndef _VANILLAPDF_CLI_GLYPH_LIST_H
#define _VANILLAPDF_CLI_GLYPH_LIST_H

#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {

// Which list a glyph name is looked up in. The Zapf Dingbats names ("a12") are
// too generic to be tried for any other font.
enum class GlyphNameSet {
    Standard,
    ZapfDingbats,
};

// Map a glyph name to Unicode, following the Adobe Glyph List specification:
// suffixes after a period are dropped, names joined with underscores are
// ligatures, and uniXXXX / uXXXXXX name the code points directly.
//
// The glyph list assigns some names (small capitals, old style digits, bracket
// pieces) to the private use area; those map to their regular equivalents.
//
// Returns an empty string for a name that has no known meaning.
std::u32string glyph_name_to_unicode(std::string_view name, GlyphNameSet name_set = GlyphNameSet::Standard);

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_GLYPH_LIST_H */
