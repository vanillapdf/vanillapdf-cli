#include <cstdint>
#include <limits>
#include <vector>

#include <gtest/gtest.h>

#include "signature/byte_range_utils.h"

using namespace vanillapdf::cli::signature;

using Ranges = std::vector<SignedRange>;

static const std::int64_t MAXIMUM = std::numeric_limits<std::int64_t>::max();

TEST(ByteRangeUtils, AcceptsRangesWithinTheFile) {
    EXPECT_TRUE(ByteRangeUtils::AreValid(Ranges({{0, 10}, {20, 80}}), 100));
    EXPECT_TRUE(ByteRangeUtils::AreValid(Ranges({{0, 0}, {100, 0}}), 100));
}

TEST(ByteRangeUtils, RejectsRangesOutsideTheFile) {
    EXPECT_FALSE(ByteRangeUtils::AreValid(Ranges(), 100));
    EXPECT_FALSE(ByteRangeUtils::AreValid(Ranges({{0, 101}}), 100));
    EXPECT_FALSE(ByteRangeUtils::AreValid(Ranges({{101, 0}}), 100));
    EXPECT_FALSE(ByteRangeUtils::AreValid(Ranges({{-1, 10}}), 100));
    EXPECT_FALSE(ByteRangeUtils::AreValid(Ranges({{0, -1}}), 100));
    EXPECT_FALSE(ByteRangeUtils::AreValid(Ranges({{50, MAXIMUM}}), 100));
    EXPECT_FALSE(ByteRangeUtils::AreValid(Ranges({{MAXIMUM, MAXIMUM}}), 100));
}

// Repeating a range could make the signed data much larger than the file
TEST(ByteRangeUtils, RejectsOverlappingRanges) {
    EXPECT_FALSE(ByteRangeUtils::AreValid(Ranges({{0, 100}, {0, 100}}), 100));
    EXPECT_FALSE(ByteRangeUtils::AreValid(Ranges({{0, 50}, {49, 10}}), 100));
    EXPECT_FALSE(ByteRangeUtils::AreValid(Ranges({{50, 10}, {0, 10}}), 100));
}

TEST(ByteRangeUtils, FindsTheGapBetweenTwoRanges) {
    SignedRange first = {0, 10};
    SignedRange second = {18, 82};
    auto gap = ByteRangeUtils::GetGap(first, second);
    EXPECT_EQ(gap.offset, 10);
    EXPECT_EQ(gap.length, 8);
}
