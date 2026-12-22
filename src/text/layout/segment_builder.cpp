#include "text/layout/segment_builder.h"
#include "text/layout/glyph_transition.h"

#include <algorithm>

namespace vanillapdf {
namespace cli {
namespace text {

std::vector<TextSegment> SegmentBuilder::Build(const std::vector<TextGlyph>& glyphs) {
    if (glyphs.empty()) {
        return std::vector<TextSegment>();
    }

    SegmentBuilder builder(glyphs.front());
    for (const auto& glyph : glyphs) {
        builder.Add(glyph);
    }

    builder.FinishSegment();
    return builder.m_segments;
}

SegmentBuilder::SegmentBuilder(const TextGlyph& reference) : m_reference(reference) {
}

void SegmentBuilder::Add(const TextGlyph& glyph) {
    auto transition = GlyphTransition::Type::Line;
    if (m_previous != nullptr) {
        transition = GlyphTransition::Classify(*m_previous, glyph);
    }

    if (transition == GlyphTransition::Type::Line || transition == GlyphTransition::Type::Column) {
        FinishSegment();

        // White space at the start would shift the text on the character grid
        if (glyph.IsBlank()) {
            return;
        }

        StartSegment(glyph);
    }

    if (transition == GlyphTransition::Type::Word) {
        m_text.AppendSpace();
    }

    ExtendSegment(glyph);
}

void SegmentBuilder::StartSegment(const TextGlyph& glyph) {
    m_segment = TextSegment();
    m_segment.start = GetPositionAlong(glyph);
    m_segment.end = m_segment.start;
    m_segment.baseline = GetPositionAcross(glyph);
}

void SegmentBuilder::ExtendSegment(const TextGlyph& glyph) {
    auto glyph_end = GetPositionAlong(glyph) + glyph.GetAdvanceLength();
    m_text.Append(glyph.text);
    m_segment.end = std::max(m_segment.end, glyph_end);
    m_segment.size = std::max(m_segment.size, glyph.GetSize());
    m_previous = &glyph;
}

void SegmentBuilder::FinishSegment() {
    if (m_previous == nullptr) {
        return;
    }

    m_segment.text = m_text.GetText();
    m_segments.push_back(m_segment);
    m_text.Clear();
    m_previous = nullptr;
}

double SegmentBuilder::GetPositionAlong(const TextGlyph& glyph) const {
    return glyph.x * m_reference.direction_x + glyph.y * m_reference.direction_y;
}

double SegmentBuilder::GetPositionAcross(const TextGlyph& glyph) const {
    return glyph.y * m_reference.direction_x - glyph.x * m_reference.direction_y;
}

} // text
} // cli
} // vanillapdf
