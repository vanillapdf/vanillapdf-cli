#include "text/layout/text_row.h"
#include "text/layout/glyph_transition.h"

#include <algorithm>

namespace vanillapdf {
namespace cli {
namespace text {

std::vector<TextRow> TextRow::Build(std::vector<TextSegment> segments) {
    std::stable_sort(segments.begin(), segments.end(),
        [](const TextSegment& left, const TextSegment& right) { return left.baseline < right.baseline; });

    std::vector<TextRow> result;
    for (const auto& segment : segments) {
        if (result.empty() || !result.back().Contains(segment)) {
            TextRow row(segment);
            result.push_back(row);
        } else {
            result.back().Add(segment);
        }
    }

    for (auto& row : result) {
        row.SortSegments();
    }

    return result;
}

TextRow::TextRow(const TextSegment& segment) : m_baseline(segment.baseline) {
    Add(segment);
}

const std::vector<TextSegment>& TextRow::GetSegments() const {
    return m_segments;
}

double TextRow::CountLinesTo(const TextRow& next) const {
    auto line_height = LINE_HEIGHT * std::max(next.m_size, m_size);
    return (next.m_baseline - m_baseline) / line_height;
}

bool TextRow::Contains(const TextSegment& segment) const {
    auto smaller_size = std::min(m_size, segment.size);
    return !(segment.baseline - m_baseline > GlyphTransition::LINE_SHIFT * smaller_size);
}

void TextRow::Add(const TextSegment& segment) {
    m_size = std::max(m_size, segment.size);
    m_segments.push_back(segment);
}

void TextRow::SortSegments() {
    std::stable_sort(m_segments.begin(), m_segments.end(),
        [](const TextSegment& left, const TextSegment& right) { return left.start < right.start; });
}

} // text
} // cli
} // vanillapdf
