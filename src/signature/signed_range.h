#ifndef _VANILLAPDF_CLI_SIGNED_RANGE_H
#define _VANILLAPDF_CLI_SIGNED_RANGE_H

#include <cstdint>

namespace vanillapdf {
namespace cli {
namespace signature {

/**
 * @brief A part of the file that a signature covers, an entry of its /ByteRange.
 */
struct SignedRange {
    std::int64_t offset = 0;
    std::int64_t length = 0;
};

} // signature
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_SIGNED_RANGE_H */
