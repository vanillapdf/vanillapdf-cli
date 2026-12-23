#ifndef _VANILLAPDF_CLI_VERIFIED_SIGNATURE_H
#define _VANILLAPDF_CLI_VERIFIED_SIGNATURE_H

#include "signature/signature_coverage.h"
#include "signature/verification_status.h"

#include <string>

namespace vanillapdf {
namespace cli {
namespace signature {

/**
 * @brief What is known about a signature after verifying it.
 */
struct VerifiedSignature {
    int index = 0;
    VerificationStatus status = VerificationStatus::Undefined;
    std::string message;
    bool is_signature_valid = false;
    bool is_document_intact = false;
    SignatureCoverage coverage = SignatureCoverage::Undefined;
    bool is_certificate_trusted = false;
    std::string signer;
};

} // signature
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_VERIFIED_SIGNATURE_H */
