#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "signature/verification_report.h"

using namespace vanillapdf::cli::signature;

static VerifiedSignature CreateSignature(int index, SignatureCoverage coverage) {
    VerifiedSignature signature;
    signature.index = index;
    signature.status = VerificationStatus::Valid;
    signature.is_signature_valid = true;
    signature.is_document_intact = true;
    signature.coverage = coverage;
    return signature;
}

static VerificationReport CreateReport(const std::vector<VerifiedSignature>& signatures) {
    return VerificationReport("file.pdf", signatures);
}

static std::string GetWarnings(const VerificationReport& report) {
    std::ostringstream output;
    report.WriteWarnings(output);
    return output.str();
}

TEST(VerificationReport, HasNoProblemWithoutSignatures) {
    auto report = CreateReport({});
    EXPECT_TRUE(report.AreAllValid());
    EXPECT_FALSE(report.IsChangedAfterSigning());
    EXPECT_EQ(GetWarnings(report), "");

    std::ostringstream text;
    report.WriteText(text);
    EXPECT_EQ(text.str(), "File: file.pdf\nNo signatures found\n");

    std::ostringstream json;
    report.WriteJSON(json);
    auto parsed = nlohmann::json::parse(json.str());
    EXPECT_TRUE(parsed["signatures"].empty());
}

TEST(VerificationReport, IsOnlyValidWhenAllSignaturesAre) {
    auto valid = CreateSignature(1, SignatureCoverage::WholeDocument);
    EXPECT_TRUE(CreateReport({valid}).AreAllValid());

    auto untrusted = valid;
    untrusted.status = VerificationStatus::CertificateUntrusted;
    EXPECT_FALSE(CreateReport({valid, untrusted}).AreAllValid());

    auto undefined = valid;
    undefined.status = VerificationStatus::Undefined;
    EXPECT_FALSE(CreateReport({undefined}).AreAllValid());
}

TEST(VerificationReport, WarnsAboutChangesAfterTheLastSignature) {
    auto earlier = CreateSignature(1, SignatureCoverage::EarlierRevision);
    auto last = CreateSignature(2, SignatureCoverage::WholeDocument);

    auto changed = CreateReport({earlier});
    EXPECT_TRUE(changed.IsChangedAfterSigning());
    EXPECT_EQ(GetWarnings(changed), "Warning: the document was changed after the last signature\n");

    // The first signature never covers the second one
    EXPECT_FALSE(CreateReport({earlier, last}).IsChangedAfterSigning());

    // A broken signature does not vouch for the document
    last.is_document_intact = false;
    EXPECT_TRUE(CreateReport({earlier, last}).IsChangedAfterSigning());
}

TEST(VerificationReport, WarnsAboutPartsThatAreNotSigned) {
    auto partial = CreateSignature(3, SignatureCoverage::Partial);
    auto report = CreateReport({partial});
    EXPECT_FALSE(report.IsChangedAfterSigning());
    EXPECT_EQ(GetWarnings(report), "Warning: signature #3 leaves out more of the document than the signature itself\n");
}

TEST(VerificationReport, WritesText) {
    auto signature = CreateSignature(1, SignatureCoverage::WholeDocument);
    signature.message = "All good";
    signature.signer = "Test";

    std::ostringstream output;
    CreateReport({signature}).WriteText(output);
    EXPECT_EQ(output.str(),
        "File: file.pdf\n"
        "Signature #1:\n"
        "  Status: Valid\n"
        "  Message: All good\n"
        "  Signature valid: yes\n"
        "  Document intact: yes\n"
        "  Covers whole document: yes\n"
        "  Certificate trusted: no\n"
        "  Signer: Test\n");
}

// A signer could otherwise add lines that look like another signature
TEST(VerificationReport, EscapesControlCharactersInText) {
    auto signature = CreateSignature(1, SignatureCoverage::WholeDocument);
    signature.message = "First\nSecond \x1B[2J\n";
    signature.signer = "Test\nSignature #2:";

    std::ostringstream output;
    CreateReport({signature}).WriteText(output);
    auto text = output.str();
    EXPECT_NE(text.find("  Message: First, Second \\x1B[2J\n"), std::string::npos);
    EXPECT_NE(text.find("  Signer: Test\\x0ASignature #2:\n"), std::string::npos);
}

TEST(VerificationReport, WritesTheCoverageAsJSON) {
    auto whole = CreateSignature(1, SignatureCoverage::WholeDocument);
    auto earlier = CreateSignature(2, SignatureCoverage::EarlierRevision);
    auto partial = CreateSignature(3, SignatureCoverage::Partial);
    auto unknown = CreateSignature(4, SignatureCoverage::Undefined);

    std::ostringstream output;
    CreateReport({whole, earlier, partial, unknown}).WriteJSON(output);
    auto parsed = nlohmann::json::parse(output.str());
    auto signatures = parsed["signatures"];

    EXPECT_EQ(signatures[0]["coverage"], "whole_document");
    EXPECT_EQ(signatures[1]["coverage"], "earlier_revision");
    EXPECT_EQ(signatures[2]["coverage"], "partial");
    EXPECT_TRUE(signatures[3]["coverage"].is_null());
}

TEST(VerificationReport, WritesValidJSON) {
    auto signature = CreateSignature(1, SignatureCoverage::EarlierRevision);
    signature.signer = "A \"quoted\" name\n";

    VerifiedSignature unreadable;
    unreadable.index = 2;
    unreadable.status = VerificationStatus::Invalid;

    std::ostringstream output;
    CreateReport({signature, unreadable}).WriteJSON(output);
    auto parsed = nlohmann::json::parse(output.str());

    EXPECT_EQ(parsed["file"], "file.pdf");
    EXPECT_EQ(parsed["changed_after_signing"], true);
    EXPECT_EQ(parsed["signatures"][0]["status"], "Valid");
    EXPECT_EQ(parsed["signatures"][0]["signer"], "A \"quoted\" name\n");
    EXPECT_EQ(parsed["signatures"][0]["covers_whole_document"], false);
    EXPECT_EQ(parsed["signatures"][1]["status"], "Invalid");
    EXPECT_TRUE(parsed["signatures"][1]["covers_whole_document"].is_null());

    // The keys are there for every signature
    EXPECT_TRUE(parsed["signatures"][0]["message"].is_null());
    EXPECT_TRUE(parsed["signatures"][1].contains("signer"));
    EXPECT_TRUE(parsed["signatures"][1]["signer"].is_null());
}
