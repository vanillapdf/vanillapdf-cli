#include <limits>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "text/content/matrix.h"
#include "text/content/text_renderer.h"

using namespace vanillapdf::cli::text;

// A font with glyphs of half an em, so that no document is needed
class FakeFont : public FontBase {
public:
    explicit FakeFont(bool vertical) : m_vertical(vertical) {
    }

    std::vector<FontGlyph> Decode(std::string_view data) const override {
        std::vector<FontGlyph> result;
        for (char character : data) {
            FontGlyph glyph;
            glyph.text = std::u32string(1, static_cast<unsigned char>(character));
            glyph.advance = m_vertical ? -0.5 : 0.5;
            glyph.is_word_space = character == ' ';
            glyph.is_unmapped = character == '?';
            result.push_back(glyph);
        }

        return result;
    }

    bool IsVertical() const override {
        return m_vertical;
    }

    double GetHeight() const override {
        return 1;
    }

    std::shared_ptr<const std::string> GetName() const override {
        return m_name;
    }

private:
    bool m_vertical = false;
    std::shared_ptr<const std::string> m_name = std::make_shared<const std::string>("Fake");
};

static PageText make_page() {
    PageText page;
    page.width = 100;
    page.height = 100;
    return page;
}

static GraphicsState make_state(bool vertical = false) {
    GraphicsState state;
    state.font = std::make_shared<const FakeFont>(vertical);
    state.font_size = 10;
    return state;
}

TEST(Matrix, CombinesTransformations) {
    Matrix scale(2, 0, 0, 3, 0, 0);
    auto translation = Matrix::CreateTranslation(10, 20);

    auto scaled_first = scale.Then(translation).TransformPoint(1, 1);
    EXPECT_DOUBLE_EQ(scaled_first.x, 12);
    EXPECT_DOUBLE_EQ(scaled_first.y, 23);

    auto moved_first = translation.Then(scale).TransformPoint(1, 1);
    EXPECT_DOUBLE_EQ(moved_first.x, 22);
    EXPECT_DOUBLE_EQ(moved_first.y, 63);

    auto vector = scale.Then(translation).TransformVector(1, 1);
    EXPECT_DOUBLE_EQ(vector.x, 2);
    EXPECT_DOUBLE_EQ(vector.y, 3);
}

TEST(TextRenderer, AdvancesWithSpacing) {
    auto page = make_page();
    auto state = make_state();
    state.character_spacing = 1;
    state.word_spacing = 2;

    TextRenderer renderer(page);
    renderer.SetLineMatrix(Matrix::CreateTranslation(10, 50));
    renderer.ShowString(state, "a b");

    ASSERT_EQ(page.glyphs.size(), 3u);
    EXPECT_DOUBLE_EQ(page.glyphs[0].x, 10);
    EXPECT_DOUBLE_EQ(page.glyphs[1].x, 16);
    EXPECT_DOUBLE_EQ(page.glyphs[2].x, 24);
    EXPECT_DOUBLE_EQ(page.glyphs[2].y, 50);
}

TEST(TextRenderer, ScalesHorizontally) {
    auto page = make_page();
    auto state = make_state();
    state.horizontal_scaling = 2;

    TextRenderer renderer(page);
    renderer.SetLineMatrix(Matrix::CreateTranslation(10, 50));
    renderer.ShowString(state, "ab");
    EXPECT_DOUBLE_EQ(page.glyphs.at(1).x, 20);
}

TEST(TextRenderer, MovesBetweenStrings) {
    auto page = make_page();
    auto state = make_state();

    TextRenderer renderer(page);
    renderer.SetLineMatrix(Matrix::CreateTranslation(10, 50));
    renderer.ShowString(state, "a");
    renderer.MoveBack(state, 100);
    renderer.ShowString(state, "b");
    renderer.MoveLine(0, 12);
    renderer.ShowString(state, "c");

    ASSERT_EQ(page.glyphs.size(), 3u);
    EXPECT_DOUBLE_EQ(page.glyphs[1].x, 14);
    EXPECT_DOUBLE_EQ(page.glyphs[2].x, 10);
    EXPECT_DOUBLE_EQ(page.glyphs[2].y, 62);
}

TEST(TextRenderer, WritesVertically) {
    auto page = make_page();
    auto state = make_state(true);

    // The page as displayed has y growing downwards
    state.transformation = Matrix(1, 0, 0, -1, 0, 100);

    TextRenderer renderer(page);
    renderer.SetLineMatrix(Matrix::CreateTranslation(50, 80));
    renderer.ShowString(state, "ab");

    ASSERT_EQ(page.glyphs.size(), 2u);
    EXPECT_DOUBLE_EQ(page.glyphs[0].y, 20);
    EXPECT_DOUBLE_EQ(page.glyphs[1].y, 25);
    EXPECT_DOUBLE_EQ(page.glyphs[0].direction_y, 1);
}

TEST(TextRenderer, DropsInvisibleGlyphs) {
    auto page = make_page();
    auto state = make_state();
    TextRenderer renderer(page);

    // Off the page, scaled to nothing, and at a position that overflows
    for (const auto& matrix : {
        Matrix::CreateTranslation(-50, 50), Matrix::CreateTranslation(50, 500), Matrix(0, 0, 0, 0, 50, 50),
        Matrix::CreateTranslation(std::numeric_limits<double>::infinity(), 50),
        Matrix(std::numeric_limits<double>::max(), 0, 0, 1, 50, 50),
    }) {
        renderer.SetLineMatrix(matrix);
        renderer.ShowString(state, "a");
    }

    EXPECT_TRUE(page.glyphs.empty());
}

TEST(TextRenderer, CountsUnmappedCharacters) {
    auto page = make_page();
    TextRenderer renderer(page);
    renderer.ShowString(make_state(), "a?c");
    EXPECT_EQ(page.fonts["Fake"].total, 3u);
    EXPECT_EQ(page.fonts["Fake"].unmapped, 1u);
}

TEST(TextRenderer, IgnoresTextWithoutFont) {
    auto page = make_page();
    TextRenderer renderer(page);
    renderer.ShowString(GraphicsState(), "a");
    EXPECT_TRUE(page.glyphs.empty());
}

TEST(TextRenderer, LimitsTheGlyphCount) {
    auto page = make_page();
    auto state = make_state();

    // Without an advance, every glyph stays on the page
    state.character_spacing = -5;
    std::string half(TextRenderer::MAXIMUM_GLYPH_COUNT / 2, 'a');

    TextRenderer renderer(page);
    renderer.SetLineMatrix(Matrix::CreateTranslation(10, 50));
    renderer.ShowString(state, half);
    renderer.ShowString(state, half);
    EXPECT_EQ(page.glyphs.size(), TextRenderer::MAXIMUM_GLYPH_COUNT);
    EXPECT_TRUE(page.problems.empty());

    renderer.ShowString(state, "a");
    renderer.ShowString(state, "a");
    EXPECT_EQ(page.glyphs.size(), TextRenderer::MAXIMUM_GLYPH_COUNT);
    EXPECT_EQ(page.problems.size(), 1u);
}

TEST(TextRenderer, LimitsTheStringSize) {
    auto page = make_page();
    auto state = make_state();
    std::string data(TextRenderer::MAXIMUM_STRING_SIZE + 1, 'a');

    TextRenderer renderer(page);
    renderer.ShowString(state, data);
    EXPECT_EQ(page.fonts["Fake"].total, TextRenderer::MAXIMUM_STRING_SIZE);
    EXPECT_EQ(page.problems.size(), 1u);
}

TEST(PageText, LimitsTheProblems) {
    PageText page;
    for (std::size_t i = 0; i <= PageText::MAXIMUM_PROBLEM_COUNT; i++) {
        page.AddProblem("problem");
    }

    EXPECT_EQ(page.problems.size(), PageText::MAXIMUM_PROBLEM_COUNT);
}
