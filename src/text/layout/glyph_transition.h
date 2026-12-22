#ifndef _VANILLAPDF_CLI_GLYPH_TRANSITION_H
#define _VANILLAPDF_CLI_GLYPH_TRANSITION_H

#include "text/layout/text_glyph.h"

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Tells from the positions of two glyphs how the second continues the first.
 *
 * All thresholds are relative to the font size.
 */
class GlyphTransition {
public:
    enum class Type {
        Adjacent,
        Word,
        Column,
        Line,
    };

    // A wider gap between two characters separates words. Word spaces are rarely
    // below 0.2, and kerning rarely above 0.1.
    static constexpr double WORD_GAP = 0.15;

    // A larger baseline shift starts a new line. Superscripts stay below it.
    static constexpr double LINE_SHIFT = 0.5;

    static Type Classify(const TextGlyph& previous, const TextGlyph& next);

private:
    // A wider gap separates unrelated text, such as table columns
    static constexpr double COLUMN_GAP = 1.0;

    // Moving further back than this starts a new line
    static constexpr double BACKWARD_SHIFT = 1.0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_GLYPH_TRANSITION_H */
