#ifndef _VANILLAPDF_CLI_CONTENT_INTERPRETER_H
#define _VANILLAPDF_CLI_CONTENT_INTERPRETER_H

#include "text/font.h"
#include "text/layout.h"
#include "utils/handle_guard.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace vanillapdf {
namespace cli {

// The characters of a font that could not be converted to Unicode
struct UnmappedCharacters {
    std::size_t count = 0;
    std::size_t total = 0;
};

// The text of a page, in the order it was drawn
struct PageText {
    double width = 0;
    double height = 0;
    int rotation = 0;
    std::vector<TextGlyph> glyphs;

    // Parts of the page that could not be read
    std::vector<std::string> problems;

    // By font name
    std::map<std::string, UnmappedCharacters> fonts;
};

// The fonts of a document, each loaded once
class FontCache {
public:
    std::shared_ptr<const TextFont> load(ObjectHandle* font_object);

private:
    struct Entry {
        // Keeps the object alive, as its address identifies the font
        ObjectGuard object;
        std::shared_ptr<const TextFont> font;
    };

    std::map<const ObjectHandle*, Entry> m_entries;
};

// Interpret the content of a page, including the forms it draws. Throws
// PdfException when the page content cannot be parsed.
PageText extract_page_text(FileHandle* file, PageObjectHandle* page, FontCache& fonts);

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CONTENT_INTERPRETER_H */
