#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "text/layout/duplicate_glyph_filter.h"
#include "text/layout/physical_layout_formatter.h"
#include "text/layout/reading_order_formatter.h"
#include "text/layout/span_builder.h"

using namespace vanillapdf::cli::text;

static const double SIZE = 10;
static const double ADVANCE = 5;

// Glyphs of a monospaced 10 point font, half an em wide
static std::vector<TextGlyph> write(std::u32string_view text, double x, double y) {
    static const auto font_name = std::make_shared<const std::string>("Test");
    std::vector<TextGlyph> result;

    for (auto character : text) {
        TextGlyph glyph;
        glyph.text = std::u32string(1, character);
        glyph.x = x;
        glyph.y = y;
        glyph.advance_x = ADVANCE;
        glyph.font_size = SIZE;
        glyph.font_name = font_name;
        result.push_back(glyph);
        x += ADVANCE;
    }

    return result;
}

static std::vector<TextGlyph> join(const std::vector<std::vector<TextGlyph>>& parts) {
    std::vector<TextGlyph> result;
    for (const auto& part : parts) {
        result.insert(result.end(), part.begin(), part.end());
    }

    return result;
}

TEST(ReadingOrder, InsertsSpacesForGaps) {
    auto glyphs = join({write(U"Hello", 0, 20), write(U"world", 27.5, 20)});
    EXPECT_EQ(ReadingOrderFormatter().Format(glyphs), "Hello world\n");
}

TEST(ReadingOrder, IgnoresKerning) {
    auto glyphs = join({write(U"A", 0, 20), write(U"V", 4, 20), write(U"A", 10, 20)});
    EXPECT_EQ(ReadingOrderFormatter().Format(glyphs), "AVA\n");
}

TEST(ReadingOrder, DoesNotDoubleSpaces) {
    auto glyphs = join({write(U"a  ", 0, 20), write(U" b ", 30, 20)});
    EXPECT_EQ(ReadingOrderFormatter().Format(glyphs), "a b\n");
}

TEST(ReadingOrder, BreaksLines) {
    auto glyphs = join({write(U"one", 0, 20), write(U"two", 0, 32), write(U"three", 100, 32), write(U"four", 0, 32)});
    EXPECT_EQ(ReadingOrderFormatter().Format(glyphs), "one\ntwo three\nfour\n");
}

TEST(ReadingOrder, KeepsSuperscriptsOnTheLine) {
    auto superscript = write(U"2", 5, 16);
    superscript[0].font_size = 6;
    superscript[0].advance_x = 3;

    auto glyphs = join({write(U"x", 0, 20), superscript, write(U"y", 8, 20)});
    EXPECT_EQ(ReadingOrderFormatter().Format(glyphs), "x2y\n");
}

TEST(ReadingOrder, ExpandsLigatures) {
    EXPECT_EQ(ReadingOrderFormatter().Format(write(U"o\uFB03ce", 0, 20)), "office\n");
}

TEST(ReadingOrder, FollowsVerticalText) {
    std::vector<TextGlyph> glyphs = write(U"\u7E26\u66F8", 50, 20);
    for (auto& glyph : glyphs) {
        glyph.x = 50;
        glyph.advance_x = 0;
        glyph.advance_y = 10;
        glyph.direction_x = 0;
        glyph.direction_y = 1;
    }

    glyphs[1].y = 30;
    EXPECT_EQ(ReadingOrderFormatter().Format(glyphs), "\xE7\xB8\xA6\xE6\x9B\xB8\n");
}

TEST(ReadingOrder, AcceptsNoText) {
    EXPECT_EQ(ReadingOrderFormatter().Format({}), "");
    EXPECT_EQ(PhysicalLayoutFormatter().Format({}), "");
    EXPECT_TRUE(SpanBuilder::Build({}).empty());
}

TEST(DuplicateGlyphs, RemovesFakeBold) {
    auto glyphs = join({write(U"Bold", 0, 20), write(U"Bold", 0.3, 20)});
    auto result = DuplicateGlyphFilter::Filter(glyphs);
    EXPECT_EQ(ReadingOrderFormatter().Format(result), "Bold\n");
}

TEST(DuplicateGlyphs, KeepsDoubleLetters) {
    auto result = DuplicateGlyphFilter::Filter(write(U"balloon", 0, 20));
    EXPECT_EQ(ReadingOrderFormatter().Format(result), "balloon\n");
}

// Without widths every glyph of a string is at the same place
// The copy can be farther away than for small text, wherever on the page it is
TEST(DuplicateGlyphs, RemovesShadowsOfLargeText) {
    for (double size : {12.0, 20.0, 36.0, 72.0, 500.0, 3000.0}) {
        for (double x = 0; x < 10; x += 0.5) {
            TextGlyph glyph;
            glyph.text = U"T";
            glyph.x = x;
            glyph.y = 100;
            glyph.font_size = size;
            glyph.advance_x = size * 0.6;

            auto copy = glyph;
            copy.x += size * 0.09;
            copy.y += size * 0.09;
            EXPECT_EQ(DuplicateGlyphFilter::Filter({glyph, copy}).size(), 1u) << size << " at " << x;

            copy.x = x + size * 0.11;
            EXPECT_EQ(DuplicateGlyphFilter::Filter({glyph, copy}).size(), 2u) << size << " at " << x;
        }
    }
}

TEST(DuplicateGlyphs, KeepsGlyphsWithoutWidth) {
    auto glyphs = write(U"ll", 0, 20);
    for (auto& glyph : glyphs) {
        glyph.x = 0;
        glyph.advance_x = 0;
    }

    EXPECT_EQ(DuplicateGlyphFilter::Filter(glyphs).size(), 2u);
}

TEST(PhysicalLayout, AlignsColumns) {
    // Drawn column by column, which is what makes reading order unsuitable
    auto glyphs = join({
        write(U"Item", 0, 20), write(U"Tea", 0, 32),
        write(U"Price", 60, 20), write(U"3.50", 60, 32),
    });

    EXPECT_EQ(PhysicalLayoutFormatter().Format(glyphs),
        "Item        Price\n"
        "Tea         3.50\n");
}

TEST(PhysicalLayout, SortsLinesAndKeepsGaps) {
    auto glyphs = join({write(U"footer", 0, 100), write(U"title", 10, 20)});
    EXPECT_EQ(PhysicalLayoutFormatter().Format(glyphs), "  title\n\n\nfooter\n");
}

TEST(PhysicalLayout, WritesRotatedTextSeparately) {
    auto rotated = write(U"up", 300, 200);
    for (auto& glyph : rotated) {
        glyph.x = 300;
        glyph.advance_x = 0;
        glyph.advance_y = -ADVANCE;
        glyph.direction_x = 0;
        glyph.direction_y = -1;
    }

    rotated[1].y = 195;
    auto glyphs = join({rotated, write(U"main text", 0, 20)});
    EXPECT_EQ(PhysicalLayoutFormatter().Format(glyphs), "main text\n\nup\n");
}

// Text a tenth of the size of the rest must not make every gap ten times as wide
TEST(PhysicalLayout, IgnoresTinyPrint) {
    auto tiny = write(U"tiny", 0, 100);
    for (std::size_t i = 0; i < tiny.size(); i++) {
        tiny[i].x = static_cast<double>(i) * 0.5;
        tiny[i].advance_x = 0.5;
        tiny[i].font_size = 1;
    }

    auto glyphs = join({write(U"A longer line of normal text, then", 0, 20), write(U"more", 200, 20), tiny});
    EXPECT_EQ(PhysicalLayoutFormatter().Format(glyphs).find("more"), 40u);
}

TEST(PhysicalLayout, LimitsLineLength) {
    auto glyphs = join({write(U"near", 0, 20), write(U"far", 1e12, 20)});
    EXPECT_LT(PhysicalLayoutFormatter().Format(glyphs).size(), 1100u);
}

TEST(Spans, SplitsAtColumnsAndFonts) {
    auto bold = write(U"bold", 25, 20);
    auto bold_name = std::make_shared<const std::string>("Bold");
    for (auto& glyph : bold) {
        glyph.font_name = bold_name;
    }

    auto spans = SpanBuilder::Build(join({write(U"some ", 0, 20), bold, write(U"next", 100, 20)}));
    ASSERT_EQ(spans.size(), 3u);

    EXPECT_EQ(spans[0].text, "some");
    EXPECT_DOUBLE_EQ(spans[0].x, 0);
    EXPECT_DOUBLE_EQ(spans[0].y, 12);
    EXPECT_DOUBLE_EQ(spans[0].width, 20);
    EXPECT_DOUBLE_EQ(spans[0].height, 10);
    EXPECT_EQ(spans[1].text, "bold");
    EXPECT_EQ(*spans[1].font_name, "Bold");
    EXPECT_EQ(spans[2].text, "next");
    EXPECT_DOUBLE_EQ(spans[2].x, 100);
}
