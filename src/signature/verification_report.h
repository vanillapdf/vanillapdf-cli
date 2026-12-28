#ifndef _VANILLAPDF_CLI_VERIFICATION_REPORT_H
#define _VANILLAPDF_CLI_VERIFICATION_REPORT_H

#include "signature/verified_signature.h"

#include <nlohmann/json_fwd.hpp>

#include <ostream>
#include <string>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace signature {

/**
 * @brief The result of verifying all signatures of a document.
 */
class VerificationReport {
public:
    VerificationReport(const std::string& file, const std::vector<VerifiedSignature>& signatures);

    /**
     * @brief Whether no signature has a problem, which is also true when there are none.
     */
    bool AreAllValid() const;

    /**
     * @brief Whether something was added to the document after the last signature.
     */
    bool IsChangedAfterSigning() const;

    void WriteText(std::ostream& output) const;
    void WriteJSON(std::ostream& output) const;
    void WriteWarnings(std::ostream& output) const;

private:
    static void WriteSignatureText(std::ostream& output, const VerifiedSignature& signature);

    // Always has the same keys, with null for what is not known
    static nlohmann::ordered_json CreateSignatureJSON(const VerifiedSignature& signature);

    static const char* GetStatusName(VerificationStatus status);
    static const char* GetCoverageName(SignatureCoverage coverage);

    // On a single line, as messages with an error of OpenSSL have several
    static std::string FormatMessageText(const std::string& message);

    static const char* FormatFlagText(bool value);
    static const char* FormatCoverageText(SignatureCoverage coverage);

    std::string m_file;
    std::vector<VerifiedSignature> m_signatures;
};

} // signature
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_VERIFICATION_REPORT_H */
