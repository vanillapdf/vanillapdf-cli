#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "text/fonts/cmap_parser.h"
#include "text/fonts/predefined_cmaps.h"

using namespace std::string_view_literals;
using vanillapdf::cli::text::CMap;
using vanillapdf::cli::text::CMapParser;
using vanillapdf::cli::text::PredefinedCMaps;

static std::vector<std::uint32_t> split(const CMap& cmap, std::string_view data) {
    std::vector<std::uint32_t> result;
    std::size_t position = 0;
    while (position < data.size()) {
        auto code = cmap.ReadCode(data, position);
        result.push_back(code.value);
    }

    return result;
}

TEST(CMap, ParsesUnicodeCharactersAndRanges) {
    auto cmap = CMapParser::Parse(R"(
        /CIDInit /ProcSet findresource begin
        1 begincodespacerange <0000> <FFFF> endcodespacerange
        2 beginbfchar
        <0003> <0020>
        <0010> <D83DDE00>
        endbfchar
        3 beginbfrange
        <0020><0022><0041> % compact, with a comment
        <0030> <0032> [<0061> <00660069> /eacute]
        <0040> <0041> <00660066>
        endbfrange
        endcmap)");

    EXPECT_EQ(cmap.FindUnicode(0x03), U" ");
    EXPECT_EQ(cmap.FindUnicode(0x10), U"\U0001F600");
    EXPECT_EQ(cmap.FindUnicode(0x22), U"C");
    EXPECT_EQ(cmap.FindUnicode(0x23), std::nullopt);
    EXPECT_EQ(cmap.FindUnicode(0x30), U"a");
    EXPECT_EQ(cmap.FindUnicode(0x31), U"fi");
    EXPECT_EQ(cmap.FindUnicode(0x32), U"\u00E9");
    EXPECT_EQ(cmap.FindUnicode(0x41), U"fg");
}

TEST(CMap, SplitsMixedLengthCodes) {
    auto cmap = CMapParser::Parse(R"(
        2 begincodespacerange <00> <80> <8140> <9FFC> endcodespacerange)");

    const std::vector<std::uint32_t> expected = {0x41, 0x8141, 0x42};
    EXPECT_EQ(split(cmap, "\x41\x81\x41\x42"sv), expected);
}

// The second byte has a range of its own: 8130 is between 8140 and 9FFC as a
// number, but not a valid code
TEST(CMap, ChecksEveryByteOfTheCodespace) {
    auto cmap = CMapParser::Parse("1 begincodespacerange <8140> <9FFC> endcodespacerange");

    const std::vector<std::uint32_t> expected = {0x9130, 0x8240};
    EXPECT_EQ(split(cmap, "\x91\x30\x82\x40"sv), expected);
    EXPECT_EQ(split(cmap, "\x82"sv), std::vector<std::uint32_t>{0x82});
}

TEST(CMap, ParsesCharacterIdentifiers) {
    auto cmap = CMapParser::Parse(R"(
        /WMode 1 def
        1 begincodespacerange <0000> <FFFF> endcodespacerange
        1 begincidchar <0005> 7 endcidchar
        2 begincidrange <0100> <01FF> 500 <0020> <007E> 1 endcidrange)");

    EXPECT_TRUE(cmap.IsVertical());
    EXPECT_EQ(cmap.FindCID(0x05), 7u);
    EXPECT_EQ(cmap.FindCID(0x21), 2u);
    EXPECT_EQ(cmap.FindCID(0x101), 501u);
    EXPECT_EQ(cmap.FindCID(0x300), std::nullopt);
}

TEST(CMap, ExtendsPredefinedMaps) {
    auto cmap = CMapParser::Parse("/Identity-V usecmap 1 begincidchar <0005> 7 endcidchar");

    EXPECT_TRUE(cmap.IsVertical());
    EXPECT_EQ(cmap.FindCID(0x05), 7u);
    EXPECT_EQ(cmap.FindCID(0x06), 6u);
}

TEST(CMap, KnowsPredefinedMaps) {
    auto identity = PredefinedCMaps::Create("Identity-H");
    EXPECT_FALSE(identity.IsVertical());
    EXPECT_EQ(identity.FindCID(0x1234), 0x1234u);
    EXPECT_EQ(split(identity, "\x12\x34\x00\x01"sv), (std::vector<std::uint32_t>{0x1234, 0x0001}));

    auto unicode = PredefinedCMaps::Create("UniJIS-UTF16-V");
    EXPECT_TRUE(unicode.IsVertical());
    EXPECT_TRUE(unicode.IsUTF16());
    EXPECT_EQ(split(unicode, "\x30\x42\xD8\x3D\xDE\x00"sv), (std::vector<std::uint32_t>{0x3042, 0x1F600}));

    auto shift_jis = PredefinedCMaps::Create("90ms-RKSJ-H");
    EXPECT_EQ(split(shift_jis, "A\x82\xA0"sv), (std::vector<std::uint32_t>{0x41, 0x82A0}));
}

TEST(CMap, SurvivesMalformedInput) {
    for (auto data : {
        "", "<", "(", "beginbfchar", "beginbfchar <00", "beginbfrange <00> <05>",
        "beginbfrange <00> <05> [ <0041>", "beginbfrange <05> <00> <0041> endbfrange",
        "beginbfchar <0102030405060708> <0041> endbfchar", "begincodespacerange <> <> endcodespacerange",
        "beginbfchar <01> 65 endbfchar", "begincidrange <00> <FFFFFFFF> -5 endcidrange",
    }) {
        auto cmap = CMapParser::Parse(data);
        std::size_t position = 0;
        cmap.ReadCode("\x01", position);
        EXPECT_GT(position, 0u) << data;
        EXPECT_NE(cmap.FindUnicode(0x01), U"A") << data;
    }
}
