#ifndef _VANILLAPDF_CLI_SIMPLE_FONT_ENCODING_H
#define _VANILLAPDF_CLI_SIMPLE_FONT_ENCODING_H

#include "text/fonts/encoding_tables.h"
#include "text/fonts/glyph_list.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief The glyph each code of a simple font stands for.
 *
 * Combines the encoding built into the font with the /Encoding entry of its
 * dictionary, including /Differences.
 */
class SimpleFontEncoding {
public:
    SimpleFontEncoding(DictionaryObjectHandle* dictionary, std::string_view font_name);

    const std::string& GetGlyphName(std::uint8_t code) const;
    std::u32string GetText(std::uint8_t code) const;

private:
    // Font descriptor flag of fonts with characters outside the standard Latin set
    static constexpr int SYMBOLIC_FLAG = 1 << 2;

    // The encoding of a font without an /Encoding
    static BaseEncoding FindBuiltInEncoding(DictionaryObjectHandle* dictionary,
        DictionaryObjectHandle* descriptor, std::string_view font_name);

    // The encoding in the embedded font program. TrueType programs have no glyph
    // names, and are not read.
    static std::optional<GlyphNames> ReadEmbeddedEncoding(DictionaryObjectHandle* descriptor);

    void LoadGlyphNames(ObjectHandle* encoding, DictionaryObjectHandle* descriptor, BaseEncoding built_in);
    void ApplyDifferences(ObjectHandle* encoding);

    GlyphNames m_glyph_names;
    GlyphNameSet m_name_set = GlyphNameSet::Standard;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_SIMPLE_FONT_ENCODING_H */
