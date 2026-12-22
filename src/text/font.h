#ifndef _VANILLAPDF_CLI_FONT_H
#define _VANILLAPDF_CLI_FONT_H

#include "text/cmap.h"
#include "text/font_program.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace vanillapdf {
namespace cli {

// A character of a shown string. Distances are in text space units, that is
// relative to a font size of 1.
struct FontGlyph {
    std::u32string text;

    // The displacement to the next glyph: horizontal, or vertical for fonts with
    // vertical writing
    double advance = 0;

    // Word spacing applies to the single byte code 32 only
    bool is_word_space = false;

    // No Unicode value is known, and the text is a replacement character
    bool is_unmapped = false;
};

// Decodes strings shown in a font to Unicode and measures them
class TextFont {
public:
    // Load a font dictionary. Missing or broken entries degrade the result, but
    // never fail.
    explicit TextFont(DictionaryObjectHandle* dictionary);

    std::vector<FontGlyph> decode(std::string_view data) const;

    // The font name without a subset tag
    std::shared_ptr<const std::string> name() const;

    bool is_vertical() const;

    // The height of the glyphs at font size 1. Differs from 1 for Type3 fonts,
    // which have a coordinate system of their own.
    double height() const;

private:
    void load_simple(DictionaryObjectHandle* dictionary, const std::string& subtype);
    void load_simple_widths(DictionaryObjectHandle* dictionary, DictionaryObjectHandle* descriptor,
        const GlyphNames& glyph_names);
    void load_type3_metrics(DictionaryObjectHandle* dictionary);
    void load_composite(DictionaryObjectHandle* dictionary);
    void load_composite_widths(DictionaryObjectHandle* descendant);
    void load_vertical_advances(DictionaryObjectHandle* descendant);

    std::optional<std::u32string> find_unicode(std::uint32_t code) const;
    FontGlyph decode_simple(std::uint8_t code) const;
    FontGlyph decode_composite(const CharacterCode& code) const;

    std::shared_ptr<const std::string> m_name;
    std::optional<CMap> m_to_unicode;

    // ToUnicode is the name Identity-H, so that codes are Unicode values
    bool m_codes_are_unicode = false;

    bool m_composite = false;
    double m_height = 1;

    // Simple fonts
    std::array<std::u32string, 256> m_encoding_text;
    std::array<double, 256> m_simple_widths = {};

    // Composite fonts, by character identifier
    CMap m_encoding;
    std::unordered_map<std::uint32_t, double> m_composite_widths;
    std::unordered_map<std::uint32_t, double> m_vertical_advances;
    double m_default_width = 1;
    double m_default_vertical_advance = -1;
};

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_FONT_H */
