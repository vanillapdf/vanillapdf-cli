#include "text/layout/glyph_transition.h"

#include <algorithm>
#include <cmath>

namespace vanillapdf {
namespace cli {
namespace text {

GlyphTransition::Type GlyphTransition::Classify(const TextGlyph& previous, const TextGlyph& next) {
    if (!previous.HasSameDirection(next)) {
        return Type::Line;
    }

    // The distance along the writing direction and across it
    auto delta_x = next.x - previous.x;
    auto delta_y = next.y - previous.y;
    auto along = delta_x * previous.direction_x + delta_y * previous.direction_y;
    auto across = delta_y * previous.direction_x - delta_x * previous.direction_y;

    // The larger size, so that superscripts stay on the line
    auto larger_size = std::max(previous.GetSize(), next.GetSize());
    if (std::abs(across) > LINE_SHIFT * larger_size || along < -BACKWARD_SHIFT * larger_size) {
        return Type::Line;
    }

    auto gap = along - previous.GetAdvanceLength();
    if (gap > COLUMN_GAP * larger_size) {
        return Type::Column;
    }

    // The smaller size, so that a small word space is still noticed
    auto smaller_size = std::min(previous.GetSize(), next.GetSize());
    if (gap > WORD_GAP * smaller_size) {
        return Type::Word;
    }

    return Type::Adjacent;
}

} // text
} // cli
} // vanillapdf
