#ifndef _VANILLAPDF_CLI_SIGNATURE_COVERAGE_UTILS_H
#define _VANILLAPDF_CLI_SIGNATURE_COVERAGE_UTILS_H

#include "signature/signature_coverage.h"
#include "signature/signed_range.h"

#include <cstdint>
#include <string_view>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace signature {

/**
 * @brief Finds out how much of a document a signature covers.
 */
class SignatureCoverageUtils {
public:
    /**
     * @brief Decides what the ranges cover.
     *
     * The ranges have to be valid. The gap is what the file has between the first two
     * of them, and the contents are the decoded /Contents of the signature.
     */
    static SignatureCoverage GetCoverage(const std::vector<SignedRange>& ranges, std::int64_t file_size,
        std::string_view gap, std::string_view contents);

    /**
     * @brief Whether the gap has nothing but the contents, as a hexadecimal string.
     */
    static bool IsSignatureOnly(std::string_view gap, std::string_view contents);

private:
    static bool HasDigitsOf(std::string_view digits, std::string_view contents);
};

} // signature
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_SIGNATURE_COVERAGE_UTILS_H */
