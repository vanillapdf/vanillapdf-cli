#include <cstdint>
#include <limits>
#include <optional>

#include <gtest/gtest.h>

#include "utils/math_utils.h"

using vanillapdf::cli::MathUtils;

static const std::uint32_t UNSIGNED_MAXIMUM = std::numeric_limits<std::uint32_t>::max();
static const int SIGNED_MAXIMUM = std::numeric_limits<int>::max();
static const int SIGNED_MINIMUM = std::numeric_limits<int>::lowest();

TEST(MathUtils, AddsUpToTheLimit) {
    EXPECT_EQ(MathUtils::SafeAdd<std::uint32_t>(UNSIGNED_MAXIMUM - 1, 1), UNSIGNED_MAXIMUM);
    EXPECT_EQ(MathUtils::SafeAdd<std::uint32_t>(UNSIGNED_MAXIMUM, 0), UNSIGNED_MAXIMUM);
    EXPECT_EQ(MathUtils::SafeAdd<std::uint32_t>(UNSIGNED_MAXIMUM, 1), std::nullopt);
    EXPECT_EQ(MathUtils::SafeAdd<std::uint32_t>(1, UNSIGNED_MAXIMUM), std::nullopt);
}

TEST(MathUtils, AddsNegativeNumbers) {
    EXPECT_EQ(MathUtils::SafeAdd(SIGNED_MAXIMUM, SIGNED_MINIMUM), -1);
    EXPECT_EQ(MathUtils::SafeAdd(SIGNED_MINIMUM, 0), SIGNED_MINIMUM);
    EXPECT_EQ(MathUtils::SafeAdd(SIGNED_MINIMUM, -1), std::nullopt);
    EXPECT_EQ(MathUtils::SafeAdd(SIGNED_MAXIMUM, 1), std::nullopt);
}

TEST(MathUtils, MultipliesUpToTheLimit) {
    EXPECT_EQ(MathUtils::SafeMultiply<std::uint32_t>(0x10000, 0xFFFF), 0xFFFF0000u);
    EXPECT_EQ(MathUtils::SafeMultiply<std::uint32_t>(0x10000, 0x10000), std::nullopt);
    EXPECT_EQ(MathUtils::SafeMultiply<std::uint32_t>(UNSIGNED_MAXIMUM, 1), UNSIGNED_MAXIMUM);
    EXPECT_EQ(MathUtils::SafeMultiply<std::uint32_t>(UNSIGNED_MAXIMUM, 0), 0u);
    EXPECT_EQ(MathUtils::SafeMultiply<std::uint32_t>(0, UNSIGNED_MAXIMUM), 0u);
}

TEST(MathUtils, TruncatesToIntegers) {
    EXPECT_EQ(MathUtils::SafeTruncate<int>(4.9), 4);
    EXPECT_EQ(MathUtils::SafeTruncate<int>(-4.9), -4);
    EXPECT_EQ(MathUtils::SafeTruncate<int>(2147483647.5), SIGNED_MAXIMUM);
    EXPECT_EQ(MathUtils::SafeTruncate<int>(-2147483648.5), SIGNED_MINIMUM);
    EXPECT_EQ(MathUtils::SafeTruncate<std::uint32_t>(-0.5), 0u);
}

TEST(MathUtils, RejectsNumbersOutOfRange) {
    EXPECT_EQ(MathUtils::SafeTruncate<int>(2147483648.0), std::nullopt);
    EXPECT_EQ(MathUtils::SafeTruncate<int>(-2147483649.0), std::nullopt);
    EXPECT_EQ(MathUtils::SafeTruncate<std::uint32_t>(-1), std::nullopt);

    // 2^64 is the double next to the maximum, which is not exact
    EXPECT_EQ(MathUtils::SafeTruncate<std::uint64_t>(18446744073709551616.0), std::nullopt);

    EXPECT_EQ(MathUtils::SafeTruncate<int>(std::numeric_limits<double>::infinity()), std::nullopt);
    EXPECT_EQ(MathUtils::SafeTruncate<int>(std::numeric_limits<double>::quiet_NaN()), std::nullopt);
}
