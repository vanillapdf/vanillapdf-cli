#include "signature/verification_report.h"
#include "utils/json_utils.h"
#include "utils/unicode_utils.h"

#include <nlohmann/json.hpp>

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
    // Stays an array when there are no signatures
    auto signatures = nlohmann::ordered_json::array();
    for (const auto& signature : m_signatures) {
        auto signature_json = CreateSignatureJSON(signature);
        signatures.push_back(signature_json);
    }

    nlohmann::ordered_json result;
    result["file"] = m_file;
    result["changed_after_signing"] = IsChangedAfterSigning();
    result["signatures"] = signatures;

    auto formatted = JSONUtils::Format(result);
    output << formatted << "\n";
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

nlohmann::ordered_json VerificationReport::CreateSignatureJSON(const VerifiedSignature& signature) {
    nlohmann::ordered_json result;
    result["index"] = signature.index;
    result["status"] = GetStatusName(signature.status);
    result["message"] = nullptr;
    result["signature_valid"] = signature.is_signature_valid;
    result["document_intact"] = signature.is_document_intact;
    result["coverage"] = nullptr;
    result["covers_whole_document"] = nullptr;
    result["certificate_trusted"] = signature.is_certificate_trusted;
    result["signer"] = nullptr;

    if (!signature.message.empty()) {
        result["message"] = signature.message;
    }

    if (signature.coverage != SignatureCoverage::Undefined) {
        result["coverage"] = GetCoverageName(signature.coverage);
        result["covers_whole_document"] = (signature.coverage == SignatureCoverage::WholeDocument);
    }

    if (!signature.signer.empty()) {
        result["signer"] = signature.signer;
    }

    return result;
}

const char* VerificationReport::GetStatusName(VerificationStatus status) {
    switch (status) {
        case VerificationStatus::Valid:                      return "Valid";
        case VerificationStatus::Invalid:                    return "Invalid";
        case VerificationStatus::CertificateExpired:         return "CertificateExpired";
        case VerificationStatus::CertificateNotYetValid:     return "CertificateNotYetValid";
        case VerificationStatus::CertificateRevoked:         return "CertificateRevoked";
        case VerificationStatus::CertificateUntrusted:       return "CertificateUntrusted";
        case VerificationStatus::DocumentModified:           return "DocumentModified";
        case VerificationStatus::WeakAlgorithm:              return "WeakAlgorithm";
        case VerificationStatus::MissingCertificate:         return "MissingCertificate";
        case VerificationStatus::Unknown:                    return "Unknown";
        case VerificationStatus::RevocationUnknown:          return "RevocationUnknown";
        case VerificationStatus::MalformedSignature:         return "MalformedSignature";
        case VerificationStatus::UnsupportedSignatureFormat: return "UnsupportedSignatureFormat";
        default:                                             return "Undefined";
    }
}

const char* VerificationReport::GetCoverageName(SignatureCoverage coverage) {
    switch (coverage) {
        case SignatureCoverage::WholeDocument:   return "whole_document";
        case SignatureCoverage::EarlierRevision: return "earlier_revision";
        case SignatureCoverage::Partial:         return "partial";
        default:                                 return "undefined";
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

const char* VerificationReport::FormatCoverageText(SignatureCoverage coverage) {
    if (coverage == SignatureCoverage::Undefined) {
        return "unknown";
    }

    return FormatFlagText(coverage == SignatureCoverage::WholeDocument);
}

} // signature
} // cli
} // vanillapdf
