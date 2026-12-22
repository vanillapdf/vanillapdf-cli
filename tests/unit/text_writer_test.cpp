#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "text/output/json_text_writer.h"
#include "text/output/plain_text_writer.h"

using namespace vanillapdf::cli::text;

// Gives the count of glyphs, so that the writers are tested without a layout
class FakeFormatter : public TextFormatterBase {
public:
    std::string Format(const std::vector<TextGlyph>& glyphs) const override {
        return std::to_string(glyphs.size()) + "\n";
    }
};

static PageText make_page() {
    TextGlyph glyph;
    glyph.text = U"\"";
    glyph.x = 10;
    glyph.y = 20;
    glyph.advance_x = 5.001;
    glyph.font_size = 10;
    glyph.font_name = std::make_shared<const std::string>("Test");

    PageText page;
    page.width = 612;
    page.height = 792.5;
    page.glyphs.push_back(glyph);
    return page;
}

TEST(PlainTextWriter, SeparatesPages) {
    std::ostringstream output;
    PlainTextWriter writer(output, std::make_unique<FakeFormatter>());
    writer.Begin();
    writer.WritePage(1, make_page());
    writer.WritePage(2, std::nullopt);
    writer.WritePage(3, PageText());
    writer.End();
    EXPECT_EQ(output.str(), "1\n\f\f0\n");
}

TEST(JSONTextWriter, WritesPagesAndSpans) {
    std::ostringstream output;
    JSONTextWriter writer(output, std::make_unique<FakeFormatter>());
    writer.Begin();
    writer.WritePage(1, make_page());
    writer.WritePage(2, std::nullopt);
    writer.WritePage(3, PageText());
    writer.End();

    auto pages = nlohmann::json::parse(output.str())["pages"];
    ASSERT_EQ(pages.size(), 3u);
    EXPECT_EQ(pages[0]["page"], 1);
    EXPECT_EQ(pages[0]["height"], 792.5);
    EXPECT_EQ(pages[0]["text"], "1\n");
    EXPECT_EQ(pages[0]["spans"][0]["text"], "\"");
    EXPECT_EQ(pages[0]["spans"][0]["y"], 12);
    EXPECT_EQ(pages[0]["spans"][0]["width"], 5);
    EXPECT_TRUE(pages[1]["text"].is_null());
    EXPECT_TRUE(pages[1]["spans"].empty());
    EXPECT_TRUE(pages[2]["spans"].empty());
}

TEST(JSONTextWriter, WritesADocumentWithoutPages) {
    std::ostringstream output;
    JSONTextWriter writer(output, std::make_unique<FakeFormatter>());
    writer.Begin();
    writer.End();
    EXPECT_TRUE(nlohmann::json::parse(output.str())["pages"].empty());
}

TEST(JSONTextWriter, WritesHugeAndInvalidNumbers) {
    auto page = make_page();
    page.width = 1e307;
    page.height = std::numeric_limits<double>::infinity();
    page.glyphs[0].x = std::numeric_limits<double>::quiet_NaN();

    std::ostringstream output;
    JSONTextWriter writer(output, std::make_unique<FakeFormatter>());
    writer.Begin();
    writer.WritePage(1, page);
    writer.End();

    auto result = nlohmann::json::parse(output.str())["pages"][0];
    EXPECT_EQ(result["width"], 1e307);
    EXPECT_TRUE(result["height"].is_null());
    EXPECT_TRUE(result["spans"][0]["x"].is_null());
}
