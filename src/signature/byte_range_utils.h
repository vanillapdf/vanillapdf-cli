#ifndef _VANILLAPDF_CLI_BYTE_RANGE_UTILS_H
#define _VANILLAPDF_CLI_BYTE_RANGE_UTILS_H

#include "signature/signed_range.h"

#include <cstdint>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace signature {

/**
 * @brief Works with the ranges of a signature, which come from the document.
 */
class ByteRangeUtils {
public:
    /**
     * @brief Whether the ranges lie within the file, in order and without overlapping.
     *
     * The signed data is then never larger than the file.
     */
    static bool AreValid(const std::vector<SignedRange>& ranges, std::int64_t file_size);

    /**
     * @brief The part of the file between two ranges, which have to be valid.
     */
    static SignedRange GetGap(const SignedRange& first, const SignedRange& second);
};

} // signature
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_BYTE_RANGE_UTILS_H */
