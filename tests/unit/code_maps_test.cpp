#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "text/extraction_limits.h"
#include "text/fonts/advance_map.h"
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
    std::u32string long_text(ExtractionLimits::MAXIMUM_CHARACTER_TEXT_LENGTH + 1, U'A');
    UnicodeMap map;
    map.AddCharacter(1, long_text);
    map.AddRange(2, 3, long_text);
    EXPECT_EQ(map.Find(1)->size(), ExtractionLimits::MAXIMUM_CHARACTER_TEXT_LENGTH);
    EXPECT_EQ(map.Find(3)->size(), ExtractionLimits::MAXIMUM_CHARACTER_TEXT_LENGTH);
}

TEST(AdvanceMap, ReplacesEarlierValues) {
    AdvanceMap map;
    map.SetRange(10, 20, 1);
    map.SetRange(13, 15, 2);
    map.SetRange(5, 10, 3);

    EXPECT_EQ(map.Find(4), std::nullopt);
    EXPECT_EQ(map.Find(5), 3);
    EXPECT_EQ(map.Find(10), 3);
    EXPECT_EQ(map.Find(11), 1);
    EXPECT_EQ(map.Find(13), 2);
    EXPECT_EQ(map.Find(15), 2);
    EXPECT_EQ(map.Find(16), 1);
    EXPECT_EQ(map.Find(20), 1);
    EXPECT_EQ(map.Find(21), std::nullopt);

    map.SetRange(0, 30, 4);
    EXPECT_EQ(map.Find(14), 4);
    EXPECT_EQ(map.Find(31), std::nullopt);
}

TEST(AdvanceMap, HandlesTheEdges) {
    AdvanceMap map;
    EXPECT_EQ(map.Find(0), std::nullopt);

    map.SetRange(3, 2, 1);
    EXPECT_EQ(map.Find(2), std::nullopt);

    map.SetRange(0, MAXIMUM_CODE, 1);
    map.SetRange(MAXIMUM_CODE, MAXIMUM_CODE, 2);
    EXPECT_EQ(map.Find(0), 1);
    EXPECT_EQ(map.Find(MAXIMUM_CODE - 1), 1);
    EXPECT_EQ(map.Find(MAXIMUM_CODE), 2);
}

// Compared with a plain table of all characters
TEST(AdvanceMap, MatchesATableForAnyRanges) {
    static const std::uint32_t SIZE = 40;
    std::vector<std::optional<double>> table(SIZE);
    AdvanceMap map;
    std::uint32_t random = 1;

    for (int i = 0; i < 2000; i++) {
        random = random * 1103515245u + 12345u;
        auto low = (random >> 8) % SIZE;
        auto high = (random >> 16) % SIZE;
        map.SetRange(low, high, i);
        for (auto cid = low; cid <= high; cid++) {
            table[cid] = i;
        }

        for (std::uint32_t cid = 0; cid < SIZE; cid++) {
            ASSERT_EQ(map.Find(cid), table[cid]) << "after " << i << " ranges, character " << cid;
        }
    }
}
