#include "signature/verification_report.h"
#include "utils/json.h"
#include "utils/unicode_utils.h"

#include <sstream>

namespace vanillapdf {
namespace cli {
namespace signature {

VerificationReport::VerificationReport(const std::string& file, const std::vector<VerifiedSignature>& signatures)
    : m_file(file), m_signatures(signatures) {
}

bool VerificationReport::AreAllValid() const {
    for (const auto& signature : m_signatures) {
        if (signature.status != VerificationStatus::Valid) {
            return false;
        }
    }

    return true;
}

bool VerificationReport::IsChangedAfterSigning() const {
    // Earlier signatures never cover the later ones, so a single one that covers
    // everything is enough
    bool has_earlier_revision = false;
    for (const auto& signature : m_signatures) {
        bool is_intact = signature.is_signature_valid && signature.is_document_intact;
        if (is_intact && signature.coverage == SignatureCoverage::WholeDocument) {
            return false;
        }

        if (signature.coverage == SignatureCoverage::EarlierRevision) {
            has_earlier_revision = true;
        }
    }

    return has_earlier_revision;
}

void VerificationReport::WriteText(std::ostream& output) const {
    output << "File: " << m_file << "\n";
    if (m_signatures.empty()) {
        output << "No signatures found\n";
        return;
    }

    for (const auto& signature : m_signatures) {
        WriteSignatureText(output, signature);
    }
}

void VerificationReport::WriteJSON(std::ostream& output) const {
    auto escaped_file = json_escape(m_file);
    auto is_changed = IsChangedAfterSigning();

    output << "{\n";
    output << "  \"file\": " << escaped_file << ",\n";
    output << "  \"changed_after_signing\": " << FormatFlagJSON(is_changed) << ",\n";
    output << "  \"signatures\": [";

    const char* separator = "\n";
    for (const auto& signature : m_signatures) {
        output << separator;
        WriteSignatureJSON(output, signature);
        separator = ",\n";
    }

    output << "\n  ]\n}\n";
}

void VerificationReport::WriteWarnings(std::ostream& output) const {
    for (const auto& signature : m_signatures) {
        if (signature.coverage == SignatureCoverage::Partial) {
            output << "Warning: signature #" << signature.index
                << " leaves out more of the document than the signature itself\n";
        }
    }

    if (IsChangedAfterSigning()) {
        output << "Warning: the document was changed after the last signature\n";
    }
}

void VerificationReport::WriteSignatureText(std::ostream& output, const VerifiedSignature& signature) {
    output << "Signature #" << signature.index << ":\n";
    output << "  Status: " << GetStatusName(signature.status) << "\n";
    if (!signature.message.empty()) {
        auto message = FormatMessageText(signature.message);
        output << "  Message: " << message << "\n";
    }

    output << "  Signature valid: " << FormatFlagText(signature.is_signature_valid) << "\n";
    output << "  Document intact: " << FormatFlagText(signature.is_document_intact) << "\n";
    output << "  Covers whole document: " << FormatCoverageText(signature.coverage) << "\n";
    output << "  Certificate trusted: " << FormatFlagText(signature.is_certificate_trusted) << "\n";
    if (!signature.signer.empty()) {
        auto escaped_signer = UnicodeUtils::EscapeControlCharacters(signature.signer);
        output << "  Signer: " << escaped_signer << "\n";
    }
}

void VerificationReport::WriteSignatureJSON(std::ostream& output, const VerifiedSignature& signature) {
    output << "    {\n";
    output << "      \"index\": " << signature.index << ",\n";
    output << "      \"status\": \"" << GetStatusName(signature.status) << "\",\n";
    if (!signature.message.empty()) {
        auto escaped_message = json_escape(signature.message);
        output << "      \"message\": " << escaped_message << ",\n";
    }

    output << "      \"signature_valid\": " << FormatFlagJSON(signature.is_signature_valid) << ",\n";
    output << "      \"document_intact\": " << FormatFlagJSON(signature.is_document_intact) << ",\n";
    output << "      \"coverage\": " << GetCoverageJSON(signature.coverage) << ",\n";
    output << "      \"covers_whole_document\": " << FormatCoverageJSON(signature.coverage) << ",\n";
    output << "      \"certificate_trusted\": " << FormatFlagJSON(signature.is_certificate_trusted);
    if (!signature.signer.empty()) {
        auto escaped_signer = json_escape(signature.signer);
        output << ",\n      \"signer\": " << escaped_signer;
    }

    output << "\n    }";
}

const char* VerificationReport::GetStatusName(VerificationStatus status) {
    switch (status) {
        case VerificationStatus::Valid:                  return "Valid";
        case VerificationStatus::Invalid:                return "Invalid";
        case VerificationStatus::CertificateExpired:     return "CertificateExpired";
        case VerificationStatus::CertificateNotYetValid: return "CertificateNotYetValid";
        case VerificationStatus::CertificateRevoked:     return "CertificateRevoked";
        case VerificationStatus::CertificateUntrusted:   return "CertificateUntrusted";
        case VerificationStatus::DocumentModified:       return "DocumentModified";
        case VerificationStatus::WeakAlgorithm:          return "WeakAlgorithm";
        case VerificationStatus::MissingCertificate:     return "MissingCertificate";
        case VerificationStatus::Unknown:                return "Unknown";
        default:                                         return "Undefined";
    }
}

const char* VerificationReport::GetCoverageJSON(SignatureCoverage coverage) {
    switch (coverage) {
        case SignatureCoverage::WholeDocument:   return "\"whole_document\"";
        case SignatureCoverage::EarlierRevision: return "\"earlier_revision\"";
        case SignatureCoverage::Partial:         return "\"partial\"";
        default:                                 return "null";
    }
}

std::string VerificationReport::FormatMessageText(const std::string& message) {
    std::istringstream lines(message);
    std::string result;
    std::string line;

    while (std::getline(lines, line)) {
        if (!result.empty()) {
            result += ", ";
        }

        result += UnicodeUtils::EscapeControlCharacters(line);
    }

    return result;
}

const char* VerificationReport::FormatFlagText(bool value) {
    return value ? "yes" : "no";
}

const char* VerificationReport::FormatFlagJSON(bool value) {
    return value ? "true" : "false";
}

const char* VerificationReport::FormatCoverageText(SignatureCoverage coverage) {
    if (coverage == SignatureCoverage::Undefined) {
        return "unknown";
    }

    return FormatFlagText(coverage == SignatureCoverage::WholeDocument);
}

const char* VerificationReport::FormatCoverageJSON(SignatureCoverage coverage) {
    if (coverage == SignatureCoverage::Undefined) {
        return "null";
    }

    return FormatFlagJSON(coverage == SignatureCoverage::WholeDocument);
}

} // signature
} // cli
} // vanillapdf
