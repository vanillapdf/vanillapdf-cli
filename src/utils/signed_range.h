#ifndef _VANILLAPDF_CLI_SIGNED_RANGE_H
#define _VANILLAPDF_CLI_SIGNED_RANGE_H

#include <cstdint>
#include <string_view>
#include <vector>

namespace vanillapdf {
namespace cli {

// A part of the file that a signature covers, an entry of its /ByteRange
struct SignedRange {
    std::int64_t offset = 0;
    std::int64_t length = 0;
};

enum class SignatureCoverage {
    // Everything but the signature itself
    WholeDocument,

    // As above, but only up to where the file ended when it was signed. The rest was
    // added later, for example by the next person to sign.
    EarlierRevision,

    // Other parts are left out as well, so they could have any content
    Partial,
};

// Whether the ranges lie within the file, in order and without overlapping. The
// signed data is then never larger than the file.
bool are_ranges_valid(const std::vector<SignedRange>& ranges, std::int64_t file_size);

// Whether the bytes left out between two ranges are nothing but the signature: its
// contents written as a hexadecimal string, with the angle brackets
bool is_signature_only(std::string_view left_out, std::string_view contents);

// What the signature covers. The ranges have to be valid, and left_out holds the
// bytes between the first two of them.
SignatureCoverage get_signature_coverage(const std::vector<SignedRange>& ranges, std::int64_t file_size,
    std::string_view left_out, std::string_view contents);

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_SIGNED_RANGE_H */
