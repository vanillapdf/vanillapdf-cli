#include "signature/signature_verifier.h"
#include "signature/byte_range_utils.h"
#include "signature/signature_coverage_utils.h"
#include "utils/error.h"

#include <filesystem>
#include <system_error>
#include <utility>

namespace vanillapdf {
namespace cli {
namespace signature {

SignatureVerifier::SignatureVerifier(const std::string& input_path, DocumentGuard document,
    TrustedCertificateStoreGuard certificate_store, SignatureVerificationSettingsGuard settings)
    : m_input_path(input_path), m_document(std::move(document)), m_certificate_store(std::move(certificate_store)),
    m_settings(std::move(settings)) {
}

VerifiedSignature SignatureVerifier::Verify(DigitalSignatureHandle* signature) const {
    // A signature that cannot be checked must not hide the others
    try {
        return VerifyOrThrow(signature);
    } catch (const PdfException& ex) {
        VerifiedSignature result;
        result.status = VerificationStatus::Unknown;
        result.message = ex.what();
        return result;
    }
}

VerifiedSignature SignatureVerifier::VerifyOrThrow(DigitalSignatureHandle* signature) const {
    SignatureVerificationResultGuard verification;
    THROW_IF_NOT_SUCCESS(DigitalSignatureExtensions_Verify(signature, m_document, m_certificate_store, m_settings,
        verification.out()), "Failed to verify signature");

    VerifiedSignature result;
    result.status = ReadStatus(verification);
    result.message = ReadMessage(verification);
    result.is_signature_valid = ReadFlag(verification,
        SignatureVerificationResult_IsSignatureValid, "Failed to check signature validity");
    result.is_document_intact = ReadFlag(verification,
        SignatureVerificationResult_IsDocumentIntact, "Failed to check document integrity");
    result.is_certificate_trusted = ReadFlag(verification,
        SignatureVerificationResult_IsCertificateTrusted, "Failed to check certificate trust");
    result.signer = ReadSigner(verification);
    if (HasCheckedRanges(result.status)) {
        result.coverage = ReadCoverage(signature);
    }

    return result;
}

bool SignatureVerifier::HasCheckedRanges(VerificationStatus status) {
    switch (status) {
        case VerificationStatus::Undefined:
        case VerificationStatus::MalformedSignature:
        case VerificationStatus::UnsupportedSignatureFormat:
            return false;
        default:
            return true;
    }
}

SignatureCoverage SignatureVerifier::ReadCoverage(DigitalSignatureHandle* signature) const {
    auto ranges = ReadRanges(signature);
    if (ranges.size() != 2) {
        return SignatureCoverage::Partial;
    }

    auto gap_range = ByteRangeUtils::GetGap(ranges[0], ranges[1]);
    auto gap = ReadFile(gap_range);
    auto contents = ReadContents(signature);
    auto file_size = GetFileSize();
    return SignatureCoverageUtils::GetCoverage(ranges, file_size, gap, contents);
}

std::int64_t SignatureVerifier::GetFileSize() const {
    std::error_code error;
    auto file_size = std::filesystem::file_size(m_input_path, error);
    if (error) {
        throw PdfException(VANILLAPDF_ERROR_GENERAL, "Failed to get the size of the file");
    }

    return static_cast<std::int64_t>(file_size);
}

std::string SignatureVerifier::ReadFile(const SignedRange& range) const {
    InputStreamGuard stream;
    THROW_IF_NOT_SUCCESS(InputStream_CreateFromFile(m_input_path.c_str(), stream.out()), "Failed to open file");
    THROW_IF_NOT_SUCCESS(InputStream_SetInputPosition(stream, range.offset), "Failed to find the signature");

    BufferGuard buffer;
    THROW_IF_NOT_SUCCESS(InputStream_ReadBuffer(stream, range.length, buffer.out()), "Failed to read the signature");
    return ReadBuffer(buffer);
}

std::vector<SignedRange> SignatureVerifier::ReadRanges(DigitalSignatureHandle* signature) {
    ByteRangeCollectionGuard byte_ranges;
    THROW_IF_NOT_SUCCESS(DigitalSignature_GetByteRange(signature, byte_ranges.out()), "Failed to get byte range");

    size_type range_count = 0;
    THROW_IF_NOT_SUCCESS(ByteRangeCollection_GetSize(byte_ranges, &range_count), "Failed to get range count");

    std::vector<SignedRange> result;
    for (size_type i = 0; i < range_count; i++) {
        ByteRangeGuard byte_range;
        THROW_IF_NOT_SUCCESS(ByteRangeCollection_GetValue(byte_ranges, i, byte_range.out()),
            "Failed to get byte range entry");

        auto range = ReadRange(byte_range);
        result.push_back(range);
    }

    return result;
}

SignedRange SignatureVerifier::ReadRange(ByteRangeHandle* byte_range) {
    IntegerObjectGuard offset;
    THROW_IF_NOT_SUCCESS(ByteRange_GetOffset(byte_range, offset.out()), "Failed to get range offset");

    IntegerObjectGuard length;
    THROW_IF_NOT_SUCCESS(ByteRange_GetLength(byte_range, length.out()), "Failed to get range length");

    SignedRange result;
    THROW_IF_NOT_SUCCESS(IntegerObject_GetIntegerValue(offset, &result.offset), "Failed to get offset value");
    THROW_IF_NOT_SUCCESS(IntegerObject_GetIntegerValue(length, &result.length), "Failed to get length value");
    return result;
}

std::string SignatureVerifier::ReadContents(DigitalSignatureHandle* signature) {
    HexadecimalStringObjectGuard contents;
    THROW_IF_NOT_SUCCESS(DigitalSignature_GetContents(signature, contents.out()), "Failed to get signature contents");

    BufferGuard buffer;
    THROW_IF_NOT_SUCCESS(HexadecimalStringObject_GetValue(contents, buffer.out()), "Failed to get signature bytes");
    return ReadBuffer(buffer);
}

VerificationStatus SignatureVerifier::ReadStatus(SignatureVerificationResultHandle* result) {
    SignatureVerificationStatusType status = SignatureStatus_Undefined;
    THROW_IF_NOT_SUCCESS(SignatureVerificationResult_GetStatus(result, &status), "Failed to get verification status");

    switch (status) {
        case SignatureStatus_Valid:                      return VerificationStatus::Valid;
        case SignatureStatus_Invalid:                    return VerificationStatus::Invalid;
        case SignatureStatus_CertificateExpired:         return VerificationStatus::CertificateExpired;
        case SignatureStatus_CertificateNotYetValid:     return VerificationStatus::CertificateNotYetValid;
        case SignatureStatus_CertificateRevoked:         return VerificationStatus::CertificateRevoked;
        case SignatureStatus_CertificateUntrusted:       return VerificationStatus::CertificateUntrusted;
        case SignatureStatus_DocumentModified:           return VerificationStatus::DocumentModified;
        case SignatureStatus_WeakAlgorithm:              return VerificationStatus::WeakAlgorithm;
        case SignatureStatus_MissingCertificate:         return VerificationStatus::MissingCertificate;
        case SignatureStatus_Unknown:                    return VerificationStatus::Unknown;
        case SignatureStatus_RevocationUnknown:          return VerificationStatus::RevocationUnknown;
        case SignatureStatus_MalformedSignature:         return VerificationStatus::MalformedSignature;
        case SignatureStatus_UnsupportedSignatureFormat: return VerificationStatus::UnsupportedSignatureFormat;
        default:                                         return VerificationStatus::Undefined;
    }
}

bool SignatureVerifier::ReadFlag(SignatureVerificationResultHandle* result, FlagGetter getter, const char* context) {
    boolean_type flag = VANILLAPDF_RV_FALSE;
    THROW_IF_NOT_SUCCESS(getter(result, &flag), context);
    return flag != VANILLAPDF_RV_FALSE;
}

std::string SignatureVerifier::ReadMessage(SignatureVerificationResultHandle* result) {
    BufferGuard message;
    auto message_result = SignatureVerificationResult_GetMessage(result, message.out());
    if (message_result != VANILLAPDF_ERROR_SUCCESS) {
        return std::string();
    }

    return ReadBuffer(message);
}

std::string SignatureVerifier::ReadSigner(SignatureVerificationResultHandle* result) {
    BufferGuard signer;
    auto signer_result = SignatureVerificationResult_GetSignerCommonName(result, signer.out());
    if (signer_result != VANILLAPDF_ERROR_SUCCESS) {
        return std::string();
    }

    return ReadBuffer(signer);
}

std::string SignatureVerifier::ReadBuffer(BufferHandle* buffer) {
    string_type data = nullptr;
    size_type size = 0;
    THROW_IF_NOT_SUCCESS(Buffer_GetData(buffer, &data, &size), "Failed to read buffer");
    if (size == 0) {
        return std::string();
    }

    return std::string(data, size);
}

} // signature
} // cli
} // vanillapdf
