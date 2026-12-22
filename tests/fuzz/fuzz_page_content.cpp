#include "text/content/content_interpreter.h"
#include "text/layout/duplicate_glyph_filter.h"
#include "text/layout/physical_layout_formatter.h"
#include "text/layout/reading_order_formatter.h"
#include "text/layout/span_builder.h"
#include "utils/error.h"
#include "utils/handle_guard.h"
#include "utils/object_utils.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

using namespace vanillapdf::cli;
using namespace vanillapdf::cli::text;

// A page with every kind of font, a graphics state and forms that draw each other
static const std::vector<std::string> OBJECTS = {
    "<< /Type /Catalog /Pages 2 0 R >>",
    "<< /Type /Pages /Kids [3 0 R] /Count 1 >>",
    "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 300 200] /Resources 4 0 R >>",
    "<< /Font << /F1 5 0 R /F2 6 0 R /F3 8 0 R /F4 9 0 R >> /ExtGState << /G1 << /Font [6 0 R 9] >> >>\n"
        "/XObject << /X1 10 0 R /X2 11 0 R >> >>",
    "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding /WinAnsiEncoding >>",
    "<< /Type /Font /Subtype /Type0 /BaseFont /Mincho /Encoding /90ms-RKSJ-H /DescendantFonts [7 0 R] >>",
    "<< /Type /Font /Subtype /CIDFontType0 /BaseFont /Mincho /W [1 [500 600] 3 90 700] >>",
    "<< /Type /Font /Subtype /Type0 /BaseFont /Mincho /Encoding /UniJIS-UTF16-V /DescendantFonts [7 0 R] >>",
    "<< /Type /Font /Subtype /Type3 /FontMatrix [0.01 0 0 0.01 0 0] /Encoding << /Differences [97 /a /b] >>\n"
        "/FirstChar 97 /LastChar 98 /Widths [50 -50] >>",
    "<< /Type /XObject /Subtype /Form /Matrix [0 1 -1 0 9 9] /Length 28 >>\n"
        "stream\nq /X2 Do BT (outer) Tj ET Q Q\nendstream",
    "<< /Type /XObject /Subtype /Form /Resources 4 0 R /Length 29 >>\n"
        "stream\n/X1 Do BT /F1 9 Tf (in) Tj ET\nendstream",
};

static std::string create_document() {
    std::string result = "%PDF-1.7\n";
    std::string table = "0000000000 65535 f \n";
    std::size_t number = 0;

    for (const auto& object : OBJECTS) {
        auto offset = std::to_string(result.size());
        table += std::string(10 - offset.size(), '0') + offset + " 00000 n \n";
        number += 1;
        result += std::to_string(number) + " 0 obj\n" + object + "\nendobj\n";
    }

    auto size = std::to_string(OBJECTS.size() + 1);
    auto table_offset = std::to_string(result.size());
    result += "xref\n0 " + size + "\n" + table;
    result += "trailer\n<< /Size " + size + " /Root 1 0 R >>\nstartxref\n" + table_offset + "\n%%EOF\n";
    return result;
}

// Opened once, as only the content differs between the inputs
class FuzzDocument {
public:
    FuzzDocument() {
        Logging_SetSeverity(LoggingSeverity_Off);
        auto data = create_document();

        BufferGuard buffer;
        InputOutputStreamGuard stream;
        THROW_IF_NOT_SUCCESS(Buffer_CreateFromData(data.data(), data.size(), buffer.out()), "Failed to create buffer");
        THROW_IF_NOT_SUCCESS(InputOutputStream_CreateFromMemory(stream.out()), "Failed to create stream");
        THROW_IF_NOT_SUCCESS(InputOutputStream_WriteBuffer(stream, buffer), "Failed to write stream");
        THROW_IF_NOT_SUCCESS(InputOutputStream_SetInputPosition(stream, 0), "Failed to rewind stream");
        THROW_IF_NOT_SUCCESS(File_OpenStream(stream, "fuzz.pdf", m_file.out()), "Failed to open file");
        THROW_IF_NOT_SUCCESS(Document_OpenFile(m_file, m_document.out()), "Failed to open document");

        CatalogGuard catalog;
        PageTreeGuard page_tree;
        PageObjectGuard page;
        DictionaryObjectGuard dictionary;
        THROW_IF_NOT_SUCCESS(Document_GetCatalog(m_document, catalog.out()), "Failed to get catalog");
        THROW_IF_NOT_SUCCESS(Catalog_GetPages(catalog, page_tree.out()), "Failed to get page tree");
        THROW_IF_NOT_SUCCESS(PageTree_GetPage(page_tree, 1, page.out()), "Failed to get page");
        THROW_IF_NOT_SUCCESS(PageObject_GetBaseObject(page, dictionary.out()), "Failed to get dictionary");

        m_resources = ObjectUtils::FindDictionary(dictionary, "Resources");
        if (!m_resources) {
            std::abort();
        }
    }

    PageText Extract(const std::string& content) {
        PageText result;
        result.width = 300;
        result.height = 200;

        try {
            ContentInterpreter interpreter(m_file, m_font_cache, result);
            interpreter.Run(content, m_resources, Matrix());
        } catch (const PdfException&) {
            // Content that cannot be parsed, the text before it is still used
        }

        return result;
    }

private:
    FileGuard m_file;
    DocumentGuard m_document;
    DictionaryObjectGuard m_resources;
    FontCache m_font_cache;
};

// The data is the content of a page
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    static FuzzDocument document;

    std::string content(reinterpret_cast<const char*>(data), size);
    auto page = document.Extract(content);
    auto glyphs = DuplicateGlyphFilter::Filter(page.glyphs);
    ReadingOrderFormatter().Format(glyphs);
    PhysicalLayoutFormatter().Format(glyphs);
    SpanBuilder::Build(glyphs);
    return 0;
}
