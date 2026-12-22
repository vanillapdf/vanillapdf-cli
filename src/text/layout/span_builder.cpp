#include "text/layout/span_builder.h"

#include <algorithm>
#include <cmath>

namespace vanillapdf {
namespace cli {
namespace text {

std::vector<TextSpan> SpanBuilder::Build(const std::vector<TextGlyph>& glyphs) {
    SpanBuilder builder;
    for (const auto& glyph : glyphs) {
        builder.Add(glyph);
    }

    builder.FinishSpan();
    return builder.m_spans;
}

void SpanBuilder::Add(const TextGlyph& glyph) {
    auto transition = ClassifyTransition(glyph);
    if (transition == GlyphTransition::Type::Line || transition == GlyphTransition::Type::Column) {
        FinishSpan();
    } else if (transition == GlyphTransition::Type::Word) {
        m_text.AppendSpace();
    }

    m_text.Append(glyph.text);

    // White space only counts between other characters
    if (glyph.IsBlank()) {
        return;
    }

    if (m_first == nullptr) {
        m_first = &glyph;
    }

    m_last = &glyph;
}

GlyphTransition::Type SpanBuilder::ClassifyTransition(const TextGlyph& glyph) const {
    if (m_first == nullptr || !HasSameFont(glyph)) {
        return GlyphTransition::Type::Line;
    }

    return GlyphTransition::Classify(*m_last, glyph);
}

bool SpanBuilder::HasSameFont(const TextGlyph& glyph) const {
    return m_first->font_name == glyph.font_name
        && std::abs(m_first->font_size - glyph.font_size) < FONT_SIZE_TOLERANCE;
}

void SpanBuilder::FinishSpan() {
    if (m_first == nullptr) {
        return;
    }

    TextSpan span;
    span.text = m_text.GetUTF8Text();
    span.font_size = m_first->font_size;
    span.font_name = m_first->font_name;
    SetBoundingBox(span);
    m_spans.push_back(span);

    m_text.Clear();
    m_first = nullptr;
    m_last = nullptr;
}

void SpanBuilder::SetBoundingBox(TextSpan& span) const {
    auto end_x = m_last->x + m_last->advance_x;
    auto end_y = m_last->y + m_last->advance_y;

    // Pointing from the baseline to the top of the text
    auto up_x = m_first->direction_y * span.font_size;
    auto up_y = -m_first->direction_x * span.font_size;

    auto corners_x = {
        m_first->x + up_x * ASCENT, m_first->x - up_x * DESCENT,
        end_x + up_x * ASCENT, end_x - up_x * DESCENT,
    };
    auto corners_y = {
        m_first->y + up_y * ASCENT, m_first->y - up_y * DESCENT,
        end_y + up_y * ASCENT, end_y - up_y * DESCENT,
    };

    span.x = std::min(corners_x);
    span.y = std::min(corners_y);
    span.width = std::max(corners_x) - span.x;
    span.height = std::max(corners_y) - span.y;
}

} // text
} // cli
} // vanillapdf
