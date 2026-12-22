#ifndef _VANILLAPDF_CLI_TYPE3_FONT_H
#define _VANILLAPDF_CLI_TYPE3_FONT_H

#include "text/fonts/simple_font.h"

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief A font whose glyphs are drawn by content streams.
 *
 * They use a coordinate system of their own, defined by the font matrix.
 */
class Type3Font : public SimpleFont {
public:
    explicit Type3Font(DictionaryObjectHandle* dictionary);

    double GetHeight() const override;

private:
    static double LoadBoxHeight(DictionaryObjectHandle* dictionary);
    static double LoadWidestGlyph(DictionaryObjectHandle* dictionary);

    double m_height = 1;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_TYPE3_FONT_H */
