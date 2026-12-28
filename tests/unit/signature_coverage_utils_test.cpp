#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "signature/signature_coverage_utils.h"

using namespace vanillapdf::cli::signature;

using Ranges = std::vector<SignedRange>;

static const std::string CONTENTS("\x30\xAB\x00", 3);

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
