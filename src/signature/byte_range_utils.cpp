#include "signature/byte_range_utils.h"

namespace vanillapdf {
namespace cli {
namespace signature {

bool ByteRangeUtils::AreValid(const std::vector<SignedRange>& ranges, std::int64_t file_size) {
    if (ranges.empty()) {
        return false;
    }

    std::int64_t previous_end = 0;
    for (const auto& range : ranges) {
        if (range.offset < previous_end || range.offset > file_size || range.length < 0) {
            return false;
        }

        // Compared without adding them up, as the sum could overflow
        if (range.length > file_size - range.offset) {
            return false;
        }

        previous_end = range.offset + range.length;
    }

    return true;
}

SignedRange ByteRangeUtils::GetGap(const SignedRange& first, const SignedRange& second) {
    SignedRange gap;
    gap.offset = first.offset + first.length;
    gap.length = second.offset - gap.offset;
    return gap;
}

} // signature
} // cli
} // vanillapdf
