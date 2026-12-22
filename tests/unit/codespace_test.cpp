#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "text/fonts/character_code.h"
#include "text/fonts/codespace.h"

using namespace std::string_view_literals;
using namespace vanillapdf::cli::text;

static CharacterCode make_code(std::string_view bytes) {
    return CharacterCode::FromBytes(bytes).value();
}

static std::vector<std::uint32_t> split(const Codespace& codespace, std::string_view data) {
    std::vector<std::uint32_t> result;
    std::size_t position = 0;
    while (position < data.size()) {
        auto code = codespace.ReadCode(data, position);
        result.push_back(code.value);
    }

    return result;
}

TEST(CharacterCode, ReadsBigEndianBytes) {
    auto code = CharacterCode::FromBytes("\x00\x41"sv);
    ASSERT_TRUE(code.has_value());
    EXPECT_EQ(code->value, 0x41u);
    EXPECT_EQ(code->length, 2u);
    EXPECT_EQ(make_code("\xFF\xFF\xFF\xFF"sv).value, 0xFFFFFFFFu);
}

TEST(CharacterCode, LimitsTheLength) {
    EXPECT_FALSE(CharacterCode::FromBytes("").has_value());
    EXPECT_FALSE(CharacterCode::FromBytes("\x01\x02\x03\x04\x05"sv).has_value());
}

TEST(Codespace, SplitsMixedLengthCodes) {
    Codespace codespace;
    codespace.AddRange(make_code("\x00"sv), make_code("\x80"sv));
    codespace.AddRange(make_code("\x81\x40"sv), make_code("\x9F\xFC"sv));

    const std::vector<std::uint32_t> expected = {0x41, 0x8141, 0x42};
    EXPECT_EQ(split(codespace, "\x41\x81\x41\x42"sv), expected);
}

// 8130 is between 8140 and 9FFC as a number, but its second byte is out of range
TEST(Codespace, ChecksEveryByte) {
    Codespace codespace;
    codespace.AddRange(make_code("\x81\x40"sv), make_code("\x9F\xFC"sv));

    EXPECT_TRUE(codespace.Contains(make_code("\x82\x40"sv)));
    EXPECT_FALSE(codespace.Contains(make_code("\x91\x30"sv)));
    EXPECT_FALSE(codespace.Contains(make_code("\x82"sv)));
}

TEST(Codespace, SkipsInvalidCodes) {
    Codespace codespace;
    codespace.AddRange(make_code("\x81\x40"sv), make_code("\x9F\xFC"sv));

    // The last code is cut off
    const std::vector<std::uint32_t> expected = {0x9130, 0x8240, 0x82};
    EXPECT_EQ(split(codespace, "\x91\x30\x82\x40\x82"sv), expected);
}

TEST(Codespace, AssumesTwoBytesWithoutRanges) {
    const std::vector<std::uint32_t> expected = {0x0102, 0x03};
    EXPECT_EQ(split(Codespace(), "\x01\x02\x03"sv), expected);
}

TEST(Codespace, IgnoresRangesOfDifferentLengths) {
    Codespace codespace;
    codespace.AddRange(make_code("\x00"sv), make_code("\xFF\xFF"sv));
    EXPECT_FALSE(codespace.Contains(make_code("\x41"sv)));
}

TEST(Codespace, SupportsTheLongestCodes) {
    Codespace codespace;
    codespace.AddRange(make_code("\x00\x00\x00\x00"sv), make_code("\xFF\xFF\xFF\xFF"sv));

    const std::vector<std::uint32_t> expected = {0xFFFFFFFF, 0x00000001};
    EXPECT_EQ(split(codespace, "\xFF\xFF\xFF\xFF\x00\x00\x00\x01"sv), expected);
}
