#include "commands/commands.h"
#include "text/content/page_text_extractor.h"
#include "text/layout/physical_layout_formatter.h"
#include "text/layout/reading_order_formatter.h"
#include "text/output/json_text_writer.h"
#include "text/output/plain_text_writer.h"
#include "utils/error.h"
#include "utils/handle_guard.h"
#include "utils/page_range.h"
#include "utils/unicode_utils.h"

#include <CLI/CLI.hpp>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <new>
#include <optional>
#include <string>
#include <system_error>
#include <utility>

namespace vanillapdf {
namespace cli {

struct ExtractTextOptions {
    std::string input;
    std::string output;
    std::string pages;
    std::string password;
    bool layout = false;
    bool json_output = false;
};

class ExtractTextCommand {
public:
    explicit ExtractTextCommand(const ExtractTextOptions& options);

    int Run();

private:
    // The page count is what the document claims. Listing the pages of a damaged one
    // must not exhaust the memory.
    static constexpr size_type MAXIMUM_PAGE_COUNT = 10000000;

    // Give up after this many missing pages in a row, as the page count is wrong then
    static constexpr size_type MAXIMUM_MISSING_PAGES = 100;

    void OpenDocument();
    void OpenOutput();
    size_type GetPageCount() const;
    std::unique_ptr<text::TextWriterBase> CreateWriter(std::ostream& output) const;

    PageObjectGuard GetPage(size_type page_number);

    // Returns no value for a page that cannot be read, after reporting why
    std::optional<text::PageText> ExtractPage(text::PageTextExtractor& extractor, size_type page_number);

    void ReportProblem(size_type page_number, const std::string& problem);
    void PrintFontSummary() const;

    ExtractTextOptions m_options;
    FileGuard m_file;
    DocumentGuard m_document;
    PageTreeGuard m_page_tree;
    std::ofstream m_output_file;
    std::map<std::string, text::FontStatistics> m_fonts;

    // The count of pages that could not be found since the last one that was
    size_type m_missing_pages = 0;
    int m_exit_code = VANILLAPDF_CLI_ERROR_SUCCESS;
};

ExtractTextCommand::ExtractTextCommand(const ExtractTextOptions& options) : m_options(options) {
}

int ExtractTextCommand::Run() {
    OpenDocument();
    auto page_count = GetPageCount();
    auto pages = resolve_page_range(m_options.pages.empty() ? "1-last" : m_options.pages, page_count);

    if (!m_options.output.empty()) {
        OpenOutput();
    }

    std::ostream& output = m_options.output.empty() ? std::cout : m_output_file;
    text::PageTextExtractor extractor(m_file);
    auto writer = CreateWriter(output);

    writer->Begin();
    for (auto page_number : pages) {
        if (m_missing_pages >= MAXIMUM_MISSING_PAGES) {
            ReportProblem(page_number, "Too many pages are missing, the rest is left out");
            break;
        }

        auto page = ExtractPage(extractor, page_number);
        writer->WritePage(page_number, page);
    }

    writer->End();
    output.flush();
    if (!output) {
        throw PdfException(VANILLAPDF_ERROR_GENERAL, "Failed to write output");
    }

    if (g_verbose) {
        PrintFontSummary();
    }

    return m_exit_code;
}

void ExtractTextCommand::OpenDocument() {
    THROW_IF_NOT_SUCCESS(File_Open(m_options.input.c_str(), m_file.out()), "Failed to open file");
    THROW_IF_NOT_SUCCESS(Document_OpenFile(m_file, m_document.out()), "Failed to open document");

    // The password must be set after the file is initialized. It may be empty for
    // documents that only restrict permissions.
    boolean_type encrypted = VANILLAPDF_RV_FALSE;
    THROW_IF_NOT_SUCCESS(File_IsEncrypted(m_file, &encrypted), "Failed to determine encryption state");
    if (encrypted == VANILLAPDF_RV_TRUE) {
        THROW_IF_NOT_SUCCESS(File_SetEncryptionPassword(m_file, m_options.password.c_str()),
            "Failed to set password");
    }

    CatalogGuard catalog;
    THROW_IF_NOT_SUCCESS(Document_GetCatalog(m_document, catalog.out()), "Failed to get catalog");
    THROW_IF_NOT_SUCCESS(Catalog_GetPages(catalog, m_page_tree.out()), "Failed to get page tree");
}

void ExtractTextCommand::OpenOutput() {
    std::error_code error;
    if (std::filesystem::equivalent(m_options.input, m_options.output, error)) {
        throw PdfException(VANILLAPDF_ERROR_GENERAL, "The output file is the input file");
    }

    m_output_file.open(m_options.output, std::ios::binary);
    if (!m_output_file) {
        throw PdfException(VANILLAPDF_ERROR_GENERAL, "Failed to create output file");
    }
}

size_type ExtractTextCommand::GetPageCount() const {
    size_type page_count = 0;
    THROW_IF_NOT_SUCCESS(PageTree_GetPageCount(m_page_tree, &page_count), "Failed to get page count");
    if (page_count > MAXIMUM_PAGE_COUNT) {
        throw PdfException(VANILLAPDF_ERROR_GENERAL, "The document has an invalid page count");
    }

    return page_count;
}

std::unique_ptr<text::TextWriterBase> ExtractTextCommand::CreateWriter(std::ostream& output) const {
    std::unique_ptr<text::TextFormatterBase> formatter;
    if (m_options.layout) {
        formatter = std::make_unique<text::PhysicalLayoutFormatter>();
    } else {
        formatter = std::make_unique<text::ReadingOrderFormatter>();
    }

    if (m_options.json_output) {
        return std::make_unique<text::JSONTextWriter>(output, std::move(formatter));
    }

    return std::make_unique<text::PlainTextWriter>(output, std::move(formatter));
}

PageObjectGuard ExtractTextCommand::GetPage(size_type page_number) {
    PageObjectGuard page;
    m_missing_pages += 1;
    THROW_IF_NOT_SUCCESS(PageTree_GetPage(m_page_tree, page_number, page.out()), "Failed to get page");
    m_missing_pages = 0;
    return page;
}

// A damaged page does not make the text of the others less useful, so unlike in other
// commands an error here only ends the page
std::optional<text::PageText> ExtractTextCommand::ExtractPage(text::PageTextExtractor& extractor,
    size_type page_number) {
    std::optional<text::PageText> result;
    try {
        auto page = GetPage(page_number);
        result = extractor.Extract(page);
    } catch (const PdfException& ex) {
        ReportProblem(page_number, ex.what());
        return std::nullopt;
    } catch (const std::bad_alloc&) {
        ReportProblem(page_number, "Not enough memory");
        return std::nullopt;
    }

    for (const auto& problem : result->problems) {
        ReportProblem(page_number, problem);
    }

    for (const auto& [name, statistics] : result->fonts) {
        m_fonts[name].unmapped += statistics.unmapped;
        m_fonts[name].total += statistics.total;
    }

    return result;
}

void ExtractTextCommand::ReportProblem(size_type page_number, const std::string& problem) {
    // Problems contain names from the document
    auto escaped_problem = UnicodeUtils::EscapeControlCharacters(problem);
    std::cerr << "Warning: page " << page_number << ": " << escaped_problem << "\n";
    m_exit_code = VANILLAPDF_CLI_ERROR_FAILURE;
}

void ExtractTextCommand::PrintFontSummary() const {
    for (const auto& [name, statistics] : m_fonts) {
        auto escaped_name = UnicodeUtils::EscapeControlCharacters(name);
        std::cerr << "Font " << (name.empty() ? "<unnamed>" : escaped_name) << ": " << statistics.total
            << " characters, " << statistics.unmapped << " without a Unicode value\n";
    }
}

void register_extract_text(CLI::App& app, int& exit_code) {
    auto options = std::make_shared<ExtractTextOptions>();
    auto* command = app.add_subcommand("extract-text", "Extract text from a PDF document");

    command->add_option("input", options->input, "Input PDF file")
        ->required()
        ->check(CLI::ExistingFile);
    command->add_option("-o,--output", options->output, "Output text file (default: standard output)");
    command->add_option("-p,--pages", options->pages,
        "Pages to extract, e.g. 1-3,7,last or odd,!1 (default: all)");
    command->add_flag("--layout", options->layout, "Arrange the text as on the page, keeping columns aligned");
    command->add_flag("--json", options->json_output, "Output text and its positions as JSON");
    command->add_option("--password", options->password, "Password for an encrypted input");

    command->callback([options, &exit_code]() {
        ExtractTextCommand extract_text(*options);
        exit_code = extract_text.Run();
    });
}

} // cli
} // vanillapdf
