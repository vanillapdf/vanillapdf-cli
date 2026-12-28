#include "signature/byte_range_utils.h"

namespace vanillapdf {
namespace cli {
namespace signature {

SignedRange ByteRangeUtils::GetGap(const SignedRange& first, const SignedRange& second) {
    SignedRange gap;
    gap.offset = first.offset + first.length;
    gap.length = second.offset - gap.offset;
    return gap;
}

} // signature
} // cli
} // vanillapdf
