#ifndef _VANILLAPDF_CLI_SIGNATURE_COVERAGE_H
#define _VANILLAPDF_CLI_SIGNATURE_COVERAGE_H

namespace vanillapdf {
namespace cli {
namespace signature {

/**
 * @brief How much of a document a signature covers.
 */
enum class SignatureCoverage {
    // Not known, as the signature could not be read
    Undefined = 0,

    // Everything but the signature itself
    WholeDocument,

    // As above, but only up to where the file ended when it was signed. The rest was
    // added later, for example by the next person to sign.
    EarlierRevision,

    // Other parts are left out as well, so they could have any content
    Partial,
};

} // signature
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_SIGNATURE_COVERAGE_H */
