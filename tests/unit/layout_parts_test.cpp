#include <limits>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "text/layout/character_grid.h"
#include "text/layout/glyph_transition.h"
#include "text/layout/segment_builder.h"
#include "text/layout/text_line.h"
#include "text/layout/text_row.h"

using namespace vanillapdf::cli::text;

static TextGlyph make_glyph(double x, double y) {
    TextGlyph glyph;
    glyph.text = U"x";
    glyph.x = x;
    glyph.y = y;
    glyph.advance_x = 5;
    glyph.font_size = 10;
    return glyph;
}

static TextSegment make_segment(double start, double baseline) {
    TextSegment segment;
    segment.text = U"text";
    segment.start = start;
    segment.end = start + 20;
    segment.baseline = baseline;
    segment.size = 10;
    return segment;
}

TEST(GlyphTransition, ClassifiesDistances) {
    using Type = GlyphTransition::Type;
    auto first = make_glyph(0, 20);

    EXPECT_EQ(GlyphTransition::Classify(first, make_glyph(5, 20)), Type::Adjacent);
    EXPECT_EQ(GlyphTransition::Classify(first, make_glyph(6, 20)), Type::Adjacent);
    EXPECT_EQ(GlyphTransition::Classify(first, make_glyph(7, 20)), Type::Word);
    EXPECT_EQ(GlyphTransition::Classify(first, make_glyph(16, 20)), Type::Column);
    EXPECT_EQ(GlyphTransition::Classify(first, make_glyph(5, 24)), Type::Adjacent);
    EXPECT_EQ(GlyphTransition::Classify(first, make_glyph(5, 26)), Type::Line);
    EXPECT_EQ(GlyphTransition::Classify(first, make_glyph(-11, 20)), Type::Line);
}

TEST(GlyphTransition, BreaksWhereTheDirectionChanges) {
    auto rotated = make_glyph(5, 20);
    rotated.direction_x = 0;
    rotated.direction_y = 1;
    EXPECT_EQ(GlyphTransition::Classify(make_glyph(0, 20), rotated), GlyphTransition::Type::Line);
}

TEST(TextLine, CollapsesWhitespace) {
    TextLine line;
    line.AppendSpace();
    line.Append(U" a\u00A0\u2003 b\t");
    line.AppendSpace();
    EXPECT_EQ(line.GetUTF8Text(), "a b");

    line.Clear();
    EXPECT_EQ(line.GetUTF8Text(), "");
}

TEST(SegmentBuilder, SplitsAtColumns) {
    auto blank = make_glyph(40, 20);
    blank.text = U" ";

    auto segments = SegmentBuilder::Build({make_glyph(0, 20), make_glyph(5, 20), blank, make_glyph(100, 20)});
    ASSERT_EQ(segments.size(), 2u);
    EXPECT_EQ(segments[0].text, U"xx");
    EXPECT_DOUBLE_EQ(segments[0].end, 10);
    EXPECT_DOUBLE_EQ(segments[1].start, 100);
}

TEST(TextRow, SortsSegments) {
    auto rows = TextRow::Build({make_segment(50, 60), make_segment(50, 20), make_segment(0, 21)});
    ASSERT_EQ(rows.size(), 2u);
    ASSERT_EQ(rows[0].GetSegments().size(), 2u);
    EXPECT_DOUBLE_EQ(rows[0].GetSegments()[0].start, 0);
    EXPECT_NEAR(rows[0].CountLinesTo(rows[1]), 3.3, 0.1);
}

TEST(CharacterGrid, StartsAtTheMargin) {
    auto left = make_segment(30, 20);
    auto right = make_segment(80, 20);
    CharacterGrid grid({left, right});
    EXPECT_EQ(grid.GetColumn(left), 0u);
    EXPECT_EQ(grid.GetColumn(right), 10u);
}

TEST(CharacterGrid, LimitsColumns) {
    auto left = make_segment(0, 20);
    CharacterGrid grid({left});
    EXPECT_EQ(grid.GetColumn(make_segment(1e300, 20)), 1000u);
    EXPECT_EQ(grid.GetColumn(make_segment(-1e300, 20)), 0u);
    EXPECT_EQ(grid.GetColumn(make_segment(std::numeric_limits<double>::quiet_NaN(), 20)), 0u);
}
