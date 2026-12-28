#ifndef _VANILLAPDF_CLI_VERIFICATION_STATUS_H
#define _VANILLAPDF_CLI_VERIFICATION_STATUS_H

namespace vanillapdf {
namespace cli {
namespace signature {

/**
 * @brief The result of verifying a signature, as in the C API.
 */
enum class VerificationStatus {
    Undefined = 0,
    Valid,
    Invalid,
    CertificateExpired,
    CertificateNotYetValid,
    CertificateRevoked,
    CertificateUntrusted,
    DocumentModified,
    WeakAlgorithm,
    MissingCertificate,
    Unknown,
    RevocationUnknown,
    MalformedSignature,
    UnsupportedSignatureFormat,
};

} // signature
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_VERIFICATION_STATUS_H */
