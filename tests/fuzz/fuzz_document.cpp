#include "text/content/page_text_extractor.h"
#include "text/layout/physical_layout_formatter.h"
#include "text/output/json_text_writer.h"
#include "utils/error.h"
#include "utils/handle_guard.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <ostream>
#include <streambuf>
#include <utility>

using namespace vanillapdf::cli;
using namespace vanillapdf::cli::text;

// A document has pages without end when its page tree is damaged
static const size_type MAXIMUM_PAGE_COUNT = 5;

// Drops everything written to it
class NullBuffer : public std::streambuf {
protected:
    int_type overflow(int_type character) override {
        return traits_type::not_eof(character);
    }
};

static void open_document(const std::uint8_t* data, std::size_t size, FileGuard& file, DocumentGuard& document) {
    BufferGuard buffer;
    THROW_IF_NOT_SUCCESS(Buffer_CreateFromData(reinterpret_cast<const char*>(data), size, buffer.out()),
        "Failed to create buffer");

    InputOutputStreamGuard stream;
    THROW_IF_NOT_SUCCESS(InputOutputStream_CreateFromMemory(stream.out()), "Failed to create stream");
    THROW_IF_NOT_SUCCESS(InputOutputStream_WriteBuffer(stream, buffer), "Failed to write stream");
    THROW_IF_NOT_SUCCESS(InputOutputStream_SetInputPosition(stream, 0), "Failed to rewind stream");
    THROW_IF_NOT_SUCCESS(File_OpenStream(stream, "fuzz.pdf", file.out()), "Failed to open file");
    THROW_IF_NOT_SUCCESS(Document_OpenFile(file, document.out()), "Failed to open document");
}

static void extract_pages(FileHandle* file, DocumentHandle* document) {
    CatalogGuard catalog;
    PageTreeGuard page_tree;
    size_type page_count = 0;
    THROW_IF_NOT_SUCCESS(Document_GetCatalog(document, catalog.out()), "Failed to get catalog");
    THROW_IF_NOT_SUCCESS(Catalog_GetPages(catalog, page_tree.out()), "Failed to get page tree");
    THROW_IF_NOT_SUCCESS(PageTree_GetPageCount(page_tree, &page_count), "Failed to get page count");

    NullBuffer output_buffer;
    std::ostream output(&output_buffer);
    JSONTextWriter writer(output, std::make_unique<PhysicalLayoutFormatter>());
    PageTextExtractor extractor(file);

    for (size_type i = 1; i <= page_count && i <= MAXIMUM_PAGE_COUNT; i++) {
        PageObjectGuard page;
        THROW_IF_NOT_SUCCESS(PageTree_GetPage(page_tree, i, page.out()), "Failed to get page");

        std::optional<PageText> text = extractor.Extract(page);
        writer.WritePage(i, text);
    }
}

// The data is a whole document
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    Logging_SetSeverity(LoggingSeverity_Off);

    try {
        FileGuard file;
        DocumentGuard document;
        open_document(data, size, file, document);
        extract_pages(file, document);
    } catch (const PdfException&) {
        // The expected result for nearly every input
    }

    return 0;
}
