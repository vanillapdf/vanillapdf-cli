#include "text/fonts/type3_font.h"
#include "utils/object_utils.h"

#include <algorithm>
#include <cmath>

namespace vanillapdf {
namespace cli {
namespace text {

Type3Font::Type3Font(DictionaryObjectHandle* dictionary) : SimpleFont(dictionary) {
    auto matrix = ObjectUtils::FindArray(dictionary, "FontMatrix");
    auto scale_x = std::abs(ObjectUtils::GetArrayNumber(matrix, 0, GLYPH_UNIT));
    auto scale_y = std::abs(ObjectUtils::GetArrayNumber(matrix, 3, GLYPH_UNIT));
    RescaleWidths(scale_x);

    // An all zero box is allowed and means that it is unknown
    auto box_height = LoadBoxHeight(dictionary) * scale_y;
    auto widest_glyph = LoadWidestGlyph(dictionary) * scale_x;
    if (box_height > 0) {
        m_height = box_height;
    } else if (widest_glyph > 0) {
        m_height = widest_glyph;
    }
}

double Type3Font::GetHeight() const {
    return m_height;
}

double Type3Font::LoadBoxHeight(DictionaryObjectHandle* dictionary) {
    auto box = ObjectUtils::FindArray(dictionary, "FontBBox");
    auto bottom = ObjectUtils::GetArrayNumber(box, 1, 0);
    auto top = ObjectUtils::GetArrayNumber(box, 3, 0);
    return std::abs(top - bottom);
}

double Type3Font::LoadWidestGlyph(DictionaryObjectHandle* dictionary) {
    double result = 0;
    auto widths = ObjectUtils::FindArray(dictionary, "Widths");
    auto size = ObjectUtils::GetArraySize(widths);
    for (size_type i = 0; i < size; i++) {
        auto width = ObjectUtils::GetArrayNumber(widths, i, 0);
        result = std::max(result, width);
    }

    return result;
}

} // text
} // cli
} // vanillapdf
