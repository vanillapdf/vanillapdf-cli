#ifndef _VANILLAPDF_CLI_FONT_PROGRAM_H
#define _VANILLAPDF_CLI_FONT_PROGRAM_H

#include <array>
#include <optional>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {

// Glyph names by character code, empty where the encoding is undefined
using GlyphNames = std::array<std::string, 256>;

// Read the encoding built into an embedded font. LaTeX documents rely on it, as
// their fonts often have neither /Encoding nor /ToUnicode.
//
// Return no value when the data is malformed or has no encoding.

// A Type1 font program (/FontFile)
std::optional<GlyphNames> read_type1_encoding(std::string_view data);

// A CFF font program, bare or in an OpenType font (/FontFile3)
std::optional<GlyphNames> read_cff_encoding(std::string_view data);

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_FONT_PROGRAM_H */
