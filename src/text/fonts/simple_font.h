#ifndef _VANILLAPDF_CLI_SIMPLE_FONT_H
#define _VANILLAPDF_CLI_SIMPLE_FONT_H

#include "text/fonts/document_font_base.h"
#include "text/fonts/simple_font_encoding.h"

#include <array>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief A Type1, TrueType or other font with single byte codes.
 */
class SimpleFont : public DocumentFontBase {
public:
    explicit SimpleFont(DictionaryObjectHandle* dictionary);

    FontGlyph DecodeNext(std::string_view data, std::size_t& position) const override;

protected:
    // Applies a different scale to the widths than the usual GLYPH_UNIT
    void RescaleWidths(double unit);

private:
    static constexpr double FALLBACK_WIDTH = 500;

    void LoadDefaultWidths(DictionaryObjectHandle* dictionary, const SimpleFontEncoding& encoding);
    void LoadWidths(DictionaryObjectHandle* dictionary);
    FontGlyph DecodeCode(std::uint8_t code) const;

    // The text by code according to the encoding, empty where it is unknown
    std::array<std::u32string, 256> m_encoding_text;
    std::array<double, 256> m_widths = {};
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_SIMPLE_FONT_H */
