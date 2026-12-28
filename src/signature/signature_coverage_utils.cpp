#include "signature/signature_coverage_utils.h"
#include "utils/number_utils.h"

#include <cstddef>

namespace vanillapdf {
namespace cli {
namespace signature {

SignatureCoverage SignatureCoverageUtils::GetCoverage(const std::vector<SignedRange>& ranges, std::int64_t file_size,
    std::string_view gap, std::string_view contents) {
    if (ranges.size() != 2 || ranges[0].offset != 0) {
        return SignatureCoverage::Partial;
    }

    if (!IsSignatureOnly(gap, contents)) {
        return SignatureCoverage::Partial;
    }

    auto signed_end = ranges[1].offset + ranges[1].length;
    if (signed_end != file_size) {
        return SignatureCoverage::EarlierRevision;
    }

    return SignatureCoverage::WholeDocument;
}

bool SignatureCoverageUtils::IsSignatureOnly(std::string_view gap, std::string_view contents) {
    if (gap.size() < 2 || gap.front() != '<' || gap.back() != '>') {
        return false;
    }

    auto digits = gap.substr(1, gap.size() - 2);
    return HasDigitsOf(digits, contents);
}

bool SignatureCoverageUtils::HasDigitsOf(std::string_view digits, std::string_view contents) {
    if (digits.size() != contents.size() * 2) {
        return false;
    }

    for (std::size_t i = 0; i < contents.size(); i++) {
        auto byte_digits = digits.substr(i * 2, 2);
        auto value = NumberUtils::ParseHexadecimal(byte_digits);
        auto expected = static_cast<unsigned char>(contents[i]);
        if (!value.has_value() || value.value() != expected) {
            return false;
        }
    }

    return true;
}

} // signature
} // cli
} // vanillapdf
