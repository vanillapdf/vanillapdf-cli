#include "text/layout/character_grid.h"

#include <algorithm>
#include <cmath>

namespace vanillapdf {
namespace cli {
namespace text {

CharacterGrid::CharacterGrid(const std::vector<TextSegment>& segments)
    : m_margin(FindMargin(segments)), m_character_width(FindCharacterWidth(segments)) {
}

std::size_t CharacterGrid::GetColumn(const TextSegment& segment) const {
    auto column = (segment.start - m_margin) / m_character_width;

    // Extreme coordinates can give a result that is not a number, which is not above zero
    if (!(column > 0)) {
        return 0;
    }

    auto limited_column = std::min(column, MAXIMUM_COLUMN);
    return static_cast<std::size_t>(std::round(limited_column));
}

double CharacterGrid::FindMargin(const std::vector<TextSegment>& segments) {
    auto leftmost = std::min_element(segments.begin(), segments.end(),
        [](const TextSegment& left, const TextSegment& right) { return left.start < right.start; });
    return leftmost->start;
}

double CharacterGrid::CountCharacters(const std::vector<TextSegment>& segments) {
    std::size_t result = 0;
    for (const auto& segment : segments) {
        result += segment.text.size();
    }

    return static_cast<double>(result);
}

// The font size that half of the text does not exceed
double CharacterGrid::FindMedianSize(std::vector<TextSegment> segments) {
    std::sort(segments.begin(), segments.end(),
        [](const TextSegment& left, const TextSegment& right) { return left.size < right.size; });

    auto half = CountCharacters(segments) / 2;
    double passed = 0;
    for (const auto& segment : segments) {
        passed += static_cast<double>(segment.text.size());
        if (passed >= half) {
            return segment.size;
        }
    }

    return segments.back().size;
}

// Taken from dense text, as that is what would otherwise run into the column next
// to it. Tiny print and overlapping text are denser than that, and would stretch
// the whole page.
double CharacterGrid::FindCharacterWidth(std::vector<TextSegment> segments) {
    std::sort(segments.begin(), segments.end(), [](const TextSegment& left, const TextSegment& right) {
        return left.GetCharacterWidth() < right.GetCharacterWidth();
    });

    auto median_size = FindMedianSize(segments);
    auto minimum = std::max(MINIMUM_RELATIVE_WIDTH * median_size, MINIMUM_WIDTH);
    auto ignored = CountCharacters(segments) * DENSE_TEXT_RATIO;

    double passed = 0;
    for (const auto& segment : segments) {
        passed += static_cast<double>(segment.text.size());
        auto width = segment.GetCharacterWidth();
        if (width >= minimum && passed >= ignored) {
            return width;
        }
    }

    return minimum;
}

} // text
} // cli
} // vanillapdf
