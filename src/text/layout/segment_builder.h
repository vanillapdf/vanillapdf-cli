#ifndef _VANILLAPDF_CLI_SEGMENT_BUILDER_H
#define _VANILLAPDF_CLI_SEGMENT_BUILDER_H

#include "text/layout/text_glyph.h"
#include "text/layout/text_line.h"
#include "text/layout/text_segment.h"

#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Joins glyphs of one writing direction to segments.
 */
class SegmentBuilder {
public:
    static std::vector<TextSegment> Build(const std::vector<TextGlyph>& glyphs);

private:
    explicit SegmentBuilder(const TextGlyph& reference);

    void Add(const TextGlyph& glyph);
    void StartSegment(const TextGlyph& glyph);
    void ExtendSegment(const TextGlyph& glyph);
    void FinishSegment();

    double GetPositionAlong(const TextGlyph& glyph) const;
    double GetPositionAcross(const TextGlyph& glyph) const;

    // The glyph that defines the writing direction
    const TextGlyph& m_reference;

    // The last glyph of the current segment, or nullptr when there is none
    const TextGlyph* m_previous = nullptr;

    TextSegment m_segment;
    TextLine m_text;
    std::vector<TextSegment> m_segments;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_SEGMENT_BUILDER_H */
