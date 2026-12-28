#ifndef _VANILLAPDF_CLI_SIGNATURE_VERIFIER_H
#define _VANILLAPDF_CLI_SIGNATURE_VERIFIER_H

#include "signature/signature_coverage.h"
#include "signature/signed_range.h"
#include "signature/verification_status.h"
#include "signature/verified_signature.h"
#include "utils/handle_guard.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <cstdint>
#include <string>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace signature {

/**
 * @brief Verifies the signatures of a document.
 */
class SignatureVerifier {
public:
    SignatureVerifier(const std::string& input_path, DocumentGuard document,
        TrustedCertificateStoreGuard certificate_store, SignatureVerificationSettingsGuard settings);

    /**
     * @brief Verifies a signature. The message has the reason when it cannot be checked.
     */
    VerifiedSignature Verify(DigitalSignatureHandle* signature) const;

private:
    using FlagGetter = error_type (*)(SignatureVerificationResultHandle*, boolean_type*);

    VerifiedSignature VerifyOrThrow(DigitalSignatureHandle* signature) const;

    // Whether the library got as far as checking that the ranges lie within the file, in order
    // and without overlapping
    static bool HasCheckedRanges(VerificationStatus status);

    // The ranges have to be checked before, as they come from the document
    SignatureCoverage ReadCoverage(DigitalSignatureHandle* signature) const;

    std::int64_t GetFileSize() const;

    // Reads a part of the file, which has to lie within it
    std::string ReadFile(const SignedRange& range) const;

    static std::vector<SignedRange> ReadRanges(DigitalSignatureHandle* signature);
    static SignedRange ReadRange(ByteRangeHandle* byte_range);
    static std::string ReadContents(DigitalSignatureHandle* signature);
    static VerificationStatus ReadStatus(SignatureVerificationResultHandle* result);
    static bool ReadFlag(SignatureVerificationResultHandle* result, FlagGetter getter, const char* context);

    // The message and the signer are optional, and empty when they are missing
    static std::string ReadMessage(SignatureVerificationResultHandle* result);
    static std::string ReadSigner(SignatureVerificationResultHandle* result);

    static std::string ReadBuffer(BufferHandle* buffer);

    std::string m_input_path;
    DocumentGuard m_document;
    TrustedCertificateStoreGuard m_certificate_store;
    SignatureVerificationSettingsGuard m_settings;
};

} // signature
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_SIGNATURE_VERIFIER_H */
