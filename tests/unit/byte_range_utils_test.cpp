#include <gtest/gtest.h>

#include "signature/byte_range_utils.h"

using namespace vanillapdf::cli::signature;

TEST(ByteRangeUtils, FindsTheGapBetweenTwoRanges) {
    SignedRange first = {0, 10};
    SignedRange second = {18, 82};
    auto gap = ByteRangeUtils::GetGap(first, second);
    EXPECT_EQ(gap.offset, 10);
    EXPECT_EQ(gap.length, 8);
}
