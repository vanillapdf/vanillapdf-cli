#include <optional>

#include <gtest/gtest.h>

#include "utils/number_utils.h"

using vanillapdf::cli::NumberUtils;

TEST(NumberUtils, ParsesIntegers) {
    EXPECT_EQ(NumberUtils::ParseLeadingInteger("65"), 65);
    EXPECT_EQ(NumberUtils::ParseLeadingInteger("-5"), -5);
    EXPECT_EQ(NumberUtils::ParseLeadingInteger("+5"), 5);
    EXPECT_EQ(NumberUtils::ParseLeadingInteger("65.7"), 65);
    EXPECT_EQ(NumberUtils::ParseLeadingInteger("8#101"), 8);
    EXPECT_EQ(NumberUtils::ParseLeadingInteger("101", 8), 65);
    EXPECT_EQ(NumberUtils::ParseLeadingInteger("Zz", 36), 1295);
}

TEST(NumberUtils, ChecksTheRange) {
    EXPECT_EQ(NumberUtils::ParseLeadingInteger("2147483647"), 2147483647);
    EXPECT_EQ(NumberUtils::ParseLeadingInteger("2147483648"), std::nullopt);
    EXPECT_EQ(NumberUtils::ParseLeadingInteger("-2147483649"), std::nullopt);
    EXPECT_EQ(NumberUtils::ParseLeadingInteger("99999999999999999999999"), std::nullopt);
}

TEST(NumberUtils, RejectsOtherText) {
    for (auto text : {"", "+", "-", "+-5", "--5", ".5", " 5", "x"}) {
        EXPECT_EQ(NumberUtils::ParseLeadingInteger(text), std::nullopt) << text;
    }

    EXPECT_EQ(NumberUtils::ParseLeadingInteger("9", 8), std::nullopt);
}

// from_chars does not allow any other base
TEST(NumberUtils, ChecksTheBase) {
    for (auto base : {-1, 0, 1, 37, 1000}) {
        EXPECT_EQ(NumberUtils::ParseLeadingInteger("1", base), std::nullopt) << base;
    }
}

TEST(NumberUtils, ParsesHexadecimal) {
    EXPECT_EQ(NumberUtils::ParseHexadecimal("20aC"), 0x20ACu);
    EXPECT_EQ(NumberUtils::ParseHexadecimal("FFFFFFFF"), 0xFFFFFFFFu);
    EXPECT_EQ(NumberUtils::ParseHexadecimal("100000000"), std::nullopt);
    for (auto text : {"", "-1", "+1", "0x1", "12G4", "12 "}) {
        EXPECT_EQ(NumberUtils::ParseHexadecimal(text), std::nullopt) << text;
    }
}
