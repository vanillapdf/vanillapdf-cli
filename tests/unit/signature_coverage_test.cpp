#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "signature/byte_range_utils.h"
#include "signature/signature_coverage_utils.h"

using namespace vanillapdf::cli::signature;

using Ranges = std::vector<SignedRange>;

static const std::int64_t MAXIMUM = std::numeric_limits<std::int64_t>::max();
static const std::string CONTENTS("\x30\xAB\x00", 3);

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

TEST(SignatureCoverageUtils, RecognizesTheSignature) {
    EXPECT_TRUE(SignatureCoverageUtils::IsSignatureOnly("<30AB00>", CONTENTS));
    EXPECT_TRUE(SignatureCoverageUtils::IsSignatureOnly("<30ab00>", CONTENTS));

    EXPECT_FALSE(SignatureCoverageUtils::IsSignatureOnly("", CONTENTS));
    EXPECT_FALSE(SignatureCoverageUtils::IsSignatureOnly("<", CONTENTS));
    EXPECT_FALSE(SignatureCoverageUtils::IsSignatureOnly("30AB00", CONTENTS));
    EXPECT_FALSE(SignatureCoverageUtils::IsSignatureOnly("<30AB01>", CONTENTS));
    EXPECT_FALSE(SignatureCoverageUtils::IsSignatureOnly("<30AB>", CONTENTS));
    EXPECT_FALSE(SignatureCoverageUtils::IsSignatureOnly("<30ABzz>", CONTENTS));
    EXPECT_FALSE(SignatureCoverageUtils::IsSignatureOnly("<30AB00> /Hidden <00>", CONTENTS));
}

TEST(SignatureCoverageUtils, ReportsTheCoverage) {
    Ranges ranges({{0, 10}, {18, 82}});
    EXPECT_EQ(SignatureCoverageUtils::GetCoverage(ranges, 100, "<30AB00>", CONTENTS), SignatureCoverage::WholeDocument);
    EXPECT_EQ(SignatureCoverageUtils::GetCoverage(ranges, 101, "<30AB00>", CONTENTS), SignatureCoverage::EarlierRevision);
    EXPECT_EQ(SignatureCoverageUtils::GetCoverage(ranges, 100, "<hidden>", CONTENTS), SignatureCoverage::Partial);

    Ranges late_start({{1, 9}, {18, 82}});
    EXPECT_EQ(SignatureCoverageUtils::GetCoverage(late_start, 100, "<30AB00>", CONTENTS), SignatureCoverage::Partial);

    Ranges three_parts({{0, 10}, {18, 2}, {30, 70}});
    EXPECT_EQ(SignatureCoverageUtils::GetCoverage(three_parts, 100, "<30AB00>", CONTENTS), SignatureCoverage::Partial);
}
