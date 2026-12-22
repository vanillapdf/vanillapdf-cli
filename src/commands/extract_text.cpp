#include "commands/commands.h"
#include "text/content_interpreter.h"
#include "text/layout.h"
#include "utils/error.h"
#include "utils/handle_guard.h"
#include "utils/json.h"
#include "utils/page_range.h"

#include <CLI/CLI.hpp>

#include <fmt/format.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

namespace vanillapdf {
namespace cli {

namespace {

// The page count is what the document claims. Listing the pages of a damaged one
// must not exhaust the memory.
const size_type MAXIMUM_PAGE_COUNT = 10000000;

struct ExtractTextOptions {
    std::string input;
    std::string output;
    std::string pages;
    std::string password;
    bool layout = false;
    bool json_output = false;
};

// Two decimals are far below what is visible, and keep the output readable
std::string format_coordinate(double value) {
    auto rounded = std::round(value * 100) / 100;

    // Adding zero turns a negative zero into a positive one
    return fmt::format("{}", rounded + 0.0);
}

std::string format_page_text(const PageText& page, bool layout) {
    if (layout) {
        return format_physical_layout(page.glyphs);
    }

    return format_reading_order(page.glyphs);
}

void write_json_span(const TextSpan& span, std::ostream& output) {
    auto text = json_escape(span.text);
    auto x = format_coordinate(span.x);
    auto y = format_coordinate(span.y);
    auto width = format_coordinate(span.width);
    auto height = format_coordinate(span.height);
    auto font = json_escape(*span.font_name);
    auto size = format_coordinate(span.font_size);

    output << "        {\"text\": " << text << ", \"x\": " << x << ", \"y\": " << y
        << ", \"width\": " << width << ", \"height\": " << height
        << ", \"font\": " << font << ", \"size\": " << size << "}";
}

// A page that could not be read has the same keys, with null values
void write_json_page(size_type page_number, const std::optional<PageText>& page, bool layout, std::ostream& output) {
    std::string width = "null";
    std::string height = "null";
    std::string rotation = "null";
    std::string text = "null";
    std::vector<TextSpan> spans;

    if (page.has_value()) {
        auto page_text = format_page_text(page.value(), layout);
        width = format_coordinate(page->width);
        height = format_coordinate(page->height);
        rotation = std::to_string(page->rotation);
        text = json_escape(page_text);
        spans = build_spans(page->glyphs);
    }

    output << "    {\n";
    output << "      \"page\": " << page_number << ",\n";
    output << "      \"width\": " << width << ",\n";
    output << "      \"height\": " << height << ",\n";
    output << "      \"rotation\": " << rotation << ",\n";
    output << "      \"text\": " << text << ",\n";
    output << "      \"spans\": [";

    const char* separator = "\n";
    for (const auto& span : spans) {
        output << separator;
        write_json_span(span, output);
        separator = ",\n";
    }

    if (!spans.empty()) {
        output << "\n      ";
    }

    output << "]\n    }";
}

void report_problem(size_type page_number, const std::string& problem) {
    std::cerr << "Warning: page " << page_number << ": " << problem << "\n";
}

void print_font_summary(const std::map<std::string, UnmappedCharacters>& fonts) {
    for (const auto& [name, characters] : fonts) {
        std::cerr << "Font " << (name.empty() ? "<unnamed>" : name) << ": " << characters.total
            << " characters, " << characters.count << " without a Unicode value\n";
    }
}

void open_output(const ExtractTextOptions& options, std::ofstream& file) {
    std::error_code error;
    if (std::filesystem::equivalent(options.input, options.output, error)) {
        throw PdfException(VANILLAPDF_ERROR_GENERAL, "The output file is the input file");
    }

    file.open(options.output, std::ios::binary);
    if (!file) {
        throw PdfException(VANILLAPDF_ERROR_GENERAL, "Failed to create output file");
    }
}

int process_extract_text(const ExtractTextOptions& options) {
    FileGuard file;
    THROW_IF_NOT_SUCCESS(File_Open(options.input.c_str(), file.out()), "Failed to open file");

    DocumentGuard document;
    THROW_IF_NOT_SUCCESS(Document_OpenFile(file, document.out()), "Failed to open document");

    // The password must be set after the file is initialized. It may be empty for
    // documents that only restrict permissions.
    boolean_type encrypted = VANILLAPDF_RV_FALSE;
    THROW_IF_NOT_SUCCESS(File_IsEncrypted(file, &encrypted), "Failed to determine encryption state");
    if (encrypted == VANILLAPDF_RV_TRUE) {
        THROW_IF_NOT_SUCCESS(File_SetEncryptionPassword(file, options.password.c_str()), "Failed to set password");
    }

    CatalogGuard catalog;
    THROW_IF_NOT_SUCCESS(Document_GetCatalog(document, catalog.out()), "Failed to get catalog");

    PageTreeGuard page_tree;
    THROW_IF_NOT_SUCCESS(Catalog_GetPages(catalog, page_tree.out()), "Failed to get page tree");

    size_type page_count = 0;
    THROW_IF_NOT_SUCCESS(PageTree_GetPageCount(page_tree, &page_count), "Failed to get page count");
    if (page_count > MAXIMUM_PAGE_COUNT) {
        throw PdfException(VANILLAPDF_ERROR_GENERAL, "The document has an invalid page count");
    }

    auto pages = resolve_page_range(options.pages.empty() ? "1-last" : options.pages, page_count);

    std::ofstream output_file;
    if (!options.output.empty()) {
        open_output(options, output_file);
    }

    std::ostream& output = options.output.empty() ? std::cout : output_file;
    if (options.json_output) {
        output << "{\n  \"pages\": [\n";
    }

    FontCache font_cache;
    std::map<std::string, UnmappedCharacters> fonts;
    int exit_code = VANILLAPDF_CLI_ERROR_SUCCESS;
    bool is_first = true;

    for (auto page_number : pages) {
        // A damaged page does not make the text of the others less useful, so unlike
        // in other commands an error here only ends the page
        std::optional<PageText> page_text;
        try {
            PageObjectGuard page;
            THROW_IF_NOT_SUCCESS(PageTree_GetPage(page_tree, page_number, page.out()), "Failed to get page");
            page_text = extract_page_text(file, page, font_cache);
        } catch (const PdfException& ex) {
            report_problem(page_number, ex.what());
            exit_code = VANILLAPDF_CLI_ERROR_FAILURE;
        }

        if (page_text.has_value()) {
            page_text->glyphs = remove_duplicate_glyphs(page_text->glyphs);

            for (const auto& problem : page_text->problems) {
                report_problem(page_number, problem);
                exit_code = VANILLAPDF_CLI_ERROR_FAILURE;
            }

            for (const auto& [name, characters] : page_text->fonts) {
                fonts[name].count += characters.count;
                fonts[name].total += characters.total;
            }
        }

        if (options.json_output) {
            output << (is_first ? "" : ",\n");
            write_json_page(page_number, page_text, options.layout, output);
        } else {
            output << (is_first ? "" : "\f");
            if (page_text.has_value()) {
                output << format_page_text(page_text.value(), options.layout);
            }
        }

        is_first = false;
    }

    if (options.json_output) {
        output << "\n  ]\n}\n";
    }

    output.flush();
    if (!output) {
        throw PdfException(VANILLAPDF_ERROR_GENERAL, "Failed to write output");
    }

    if (g_verbose) {
        print_font_summary(fonts);
    }

    return exit_code;
}

} // namespace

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
        exit_code = process_extract_text(*options);
    });
}

} // cli
} // vanillapdf
