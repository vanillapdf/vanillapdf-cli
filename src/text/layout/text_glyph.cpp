#include "text/layout/text_glyph.h"
#include "text/layout/text_line.h"

#include <algorithm>

namespace vanillapdf {
namespace cli {
namespace text {

bool TextGlyph::IsBlank() const {
    return std::all_of(text.begin(), text.end(), TextLine::IsSpace);
}

bool TextGlyph::HasSameDirection(const TextGlyph& other) const {
    auto cosine = direction_x * other.direction_x + direction_y * other.direction_y;
    return cosine >= SAME_DIRECTION_COSINE;
}

double TextGlyph::GetAdvanceLength() const {
    return advance_x * direction_x + advance_y * direction_y;
}

double TextGlyph::GetSize() const {
    return std::max(font_size, MINIMUM_SIZE);
}

} // text
} // cli
} // vanillapdf
