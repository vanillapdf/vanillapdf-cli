#include <cstdint>
#include <limits>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "text/fonts/cid_map.h"
#include "text/fonts/unicode_map.h"

using namespace vanillapdf::cli::text;

static const std::uint32_t MAXIMUM_CODE = std::numeric_limits<std::uint32_t>::max();

TEST(UnicodeMap, CountsUpTheLastCharacter) {
    UnicodeMap map;
    map.AddRange(0x20, 0x22, U"xA");

    EXPECT_EQ(map.Find(0x1F), std::nullopt);
    EXPECT_EQ(map.Find(0x20), U"xA");
    EXPECT_EQ(map.Find(0x22), U"xC");
    EXPECT_EQ(map.Find(0x23), std::nullopt);
}

TEST(UnicodeMap, PrefersSingleCharacters) {
    UnicodeMap map;
    map.AddCharacter(0x21, U"single");
    map.AddRange(0x20, 0x22, U"A");
    EXPECT_EQ(map.Find(0x21), U"single");
}

TEST(UnicodeMap, UsesTheLastRangeAdded) {
    UnicodeMap map;
    map.AddRange(0x20, 0x22, U"A");
    map.AddRange(0x20, 0x20, U"X");
    EXPECT_EQ(map.Find(0x20), U"X");
    EXPECT_EQ(map.Find(0x21), std::nullopt);
}

TEST(UnicodeMap, IgnoresInvalidRanges) {
    UnicodeMap map;
    map.AddRange(0x22, 0x20, U"A");
    map.AddRange(0x30, 0x32, U"");
    EXPECT_EQ(map.Find(0x21), std::nullopt);
    EXPECT_EQ(map.Find(0x22), std::nullopt);
    EXPECT_EQ(map.Find(0x30), std::nullopt);
}

TEST(UnicodeMap, DetectsOverflow) {
    UnicodeMap map;
    map.AddRange(0, MAXIMUM_CODE, U"A");
    EXPECT_EQ(map.Find(MAXIMUM_CODE - 0x41), std::u32string(1, static_cast<char32_t>(MAXIMUM_CODE)));
    EXPECT_EQ(map.Find(MAXIMUM_CODE - 0x40), std::nullopt);
    EXPECT_EQ(map.Find(MAXIMUM_CODE), std::nullopt);
}

TEST(CIDMap, FindsCharactersAndRanges) {
    CIDMap map;
    map.AddCharacter(0x05, 7);
    map.AddRange(0x00, 0x10, 100);
    map.AddRange(0x20, 0x1F, 1);

    EXPECT_EQ(map.Find(0x05), 7u);
    EXPECT_EQ(map.Find(0x06), 106u);
    EXPECT_EQ(map.Find(0x11), std::nullopt);
    EXPECT_EQ(map.Find(0x20), std::nullopt);
}

TEST(CIDMap, DetectsOverflow) {
    CIDMap map;
    map.AddRange(0, MAXIMUM_CODE, 1);
    EXPECT_EQ(map.Find(MAXIMUM_CODE - 1), MAXIMUM_CODE);
    EXPECT_EQ(map.Find(MAXIMUM_CODE), std::nullopt);
}

TEST(UnicodeMap, CutsOffExcessiveText) {
    std::u32string long_text(UnicodeMap::MAXIMUM_TEXT_LENGTH + 1, U'A');
    UnicodeMap map;
    map.AddCharacter(1, long_text);
    map.AddRange(2, 3, long_text);
    EXPECT_EQ(map.Find(1)->size(), UnicodeMap::MAXIMUM_TEXT_LENGTH);
    EXPECT_EQ(map.Find(3)->size(), UnicodeMap::MAXIMUM_TEXT_LENGTH);
}
