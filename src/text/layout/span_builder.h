#ifndef _VANILLAPDF_CLI_SPAN_BUILDER_H
#define _VANILLAPDF_CLI_SPAN_BUILDER_H

#include "text/layout/glyph_transition.h"
#include "text/layout/text_glyph.h"
#include "text/layout/text_line.h"

#include <memory>
#include <string>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief A run of text on one line in one font, with its bounding box.
 */
struct TextSpan {
    std::string text;
    double x = 0;
    double y = 0;
    double width = 0;
    double height = 0;
    double font_size = 0;
    std::shared_ptr<const std::string> font_name;
};

/**
 * @brief Joins glyphs to spans, in the order they were drawn.
 */
class SpanBuilder {
public:
    static std::vector<TextSpan> Build(const std::vector<TextGlyph>& glyphs);

private:
    // The part of a line above the baseline, as fonts do not reliably specify it
    static constexpr double ASCENT = 0.8;
    static constexpr double DESCENT = 1 - ASCENT;

    static constexpr double FONT_SIZE_TOLERANCE = 0.01;

    void Add(const TextGlyph& glyph);
    void FinishSpan();
    GlyphTransition::Type ClassifyTransition(const TextGlyph& glyph) const;
    bool HasSameFont(const TextGlyph& glyph) const;

    // The box around the current span, for any writing direction
    void SetBoundingBox(TextSpan& span) const;

    // The first and last glyph of the current span, or nullptr when there is none
    const TextGlyph* m_first = nullptr;
    const TextGlyph* m_last = nullptr;

    TextLine m_text;
    std::vector<TextSpan> m_spans;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_SPAN_BUILDER_H */
