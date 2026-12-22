#include <cstdint>
#include <limits>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "utils/signed_range.h"

using namespace vanillapdf::cli;

using Ranges = std::vector<SignedRange>;

static const std::int64_t MAXIMUM = std::numeric_limits<std::int64_t>::max();
static const std::string CONTENTS("\x30\xAB\x00", 3);

TEST(SignedRange, AcceptsRangesWithinTheFile) {
    EXPECT_TRUE(are_ranges_valid(Ranges({{0, 10}, {20, 80}}), 100));
    EXPECT_TRUE(are_ranges_valid(Ranges({{0, 0}, {100, 0}}), 100));
}

TEST(SignedRange, RejectsRangesOutsideTheFile) {
    EXPECT_FALSE(are_ranges_valid(Ranges(), 100));
    EXPECT_FALSE(are_ranges_valid(Ranges({{0, 101}}), 100));
    EXPECT_FALSE(are_ranges_valid(Ranges({{101, 0}}), 100));
    EXPECT_FALSE(are_ranges_valid(Ranges({{-1, 10}}), 100));
    EXPECT_FALSE(are_ranges_valid(Ranges({{0, -1}}), 100));
    EXPECT_FALSE(are_ranges_valid(Ranges({{50, MAXIMUM}}), 100));
    EXPECT_FALSE(are_ranges_valid(Ranges({{MAXIMUM, MAXIMUM}}), 100));
}

// Repeating a range could make the signed data much larger than the file
TEST(SignedRange, RejectsOverlappingRanges) {
    EXPECT_FALSE(are_ranges_valid(Ranges({{0, 100}, {0, 100}}), 100));
    EXPECT_FALSE(are_ranges_valid(Ranges({{0, 50}, {49, 10}}), 100));
    EXPECT_FALSE(are_ranges_valid(Ranges({{50, 10}, {0, 10}}), 100));
}

TEST(SignedRange, RecognizesTheSignature) {
    EXPECT_TRUE(is_signature_only("<30AB00>", CONTENTS));
    EXPECT_TRUE(is_signature_only("<30ab00>", CONTENTS));

    EXPECT_FALSE(is_signature_only("", CONTENTS));
    EXPECT_FALSE(is_signature_only("<", CONTENTS));
    EXPECT_FALSE(is_signature_only("30AB00", CONTENTS));
    EXPECT_FALSE(is_signature_only("<30AB01>", CONTENTS));
    EXPECT_FALSE(is_signature_only("<30AB>", CONTENTS));
    EXPECT_FALSE(is_signature_only("<30ABzz>", CONTENTS));
    EXPECT_FALSE(is_signature_only("<30AB00> /Hidden <00>", CONTENTS));
}

TEST(SignedRange, ReportsTheCoverage) {
    Ranges ranges({{0, 10}, {18, 82}});
    EXPECT_EQ(get_signature_coverage(ranges, 100, "<30AB00>", CONTENTS), SignatureCoverage::WholeDocument);
    EXPECT_EQ(get_signature_coverage(ranges, 101, "<30AB00>", CONTENTS), SignatureCoverage::EarlierRevision);
    EXPECT_EQ(get_signature_coverage(ranges, 100, "<hidden>", CONTENTS), SignatureCoverage::Partial);

    Ranges late_start({{1, 9}, {18, 82}});
    EXPECT_EQ(get_signature_coverage(late_start, 100, "<30AB00>", CONTENTS), SignatureCoverage::Partial);

    Ranges three_parts({{0, 10}, {18, 2}, {30, 70}});
    EXPECT_EQ(get_signature_coverage(three_parts, 100, "<30AB00>", CONTENTS), SignatureCoverage::Partial);
}
