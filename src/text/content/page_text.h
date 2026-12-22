#ifndef _VANILLAPDF_CLI_PAGE_TEXT_H
#define _VANILLAPDF_CLI_PAGE_TEXT_H

#include "text/layout/text_glyph.h"

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief How many characters of a font could not be converted to Unicode.
 */
struct FontStatistics {
    std::size_t unmapped = 0;
    std::size_t total = 0;
};

/**
 * @brief The text of a page, in the order it was drawn.
 */
struct PageText {
    // More than anybody reads
    static constexpr std::size_t MAXIMUM_PROBLEM_COUNT = 100;

    /**
     * @brief Adds a problem, unless there are too many of them already.
     */
    void AddProblem(const std::string& problem);

    double width = 0;
    double height = 0;
    int rotation = 0;
    std::vector<TextGlyph> glyphs;

    // Parts of the page that could not be read
    std::vector<std::string> problems;

    // By font name
    std::map<std::string, FontStatistics> fonts;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_PAGE_TEXT_H */
