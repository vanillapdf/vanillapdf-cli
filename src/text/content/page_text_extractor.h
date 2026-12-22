#ifndef _VANILLAPDF_CLI_PAGE_TEXT_EXTRACTOR_H
#define _VANILLAPDF_CLI_PAGE_TEXT_EXTRACTOR_H

#include "text/content/font_cache.h"
#include "text/content/page_text.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <string>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Extracts the text of the pages of a document.
 */
class PageTextExtractor {
public:
    explicit PageTextExtractor(FileHandle* file);

    /**
     * @brief Throws PdfException when the page content cannot be parsed.
     */
    PageText Extract(PageObjectHandle* page);

private:
    // The streams of a page form a single one, divided between tokens
    static std::string ReadContent(DictionaryObjectHandle* page, std::vector<std::string>& problems);
    static std::string JoinStreams(ArrayObjectHandle* streams, std::vector<std::string>& problems);

    FileHandle* m_file = nullptr;
    FontCache m_font_cache;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_PAGE_TEXT_EXTRACTOR_H */
