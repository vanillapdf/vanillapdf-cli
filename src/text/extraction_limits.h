#ifndef _VANILLAPDF_CLI_EXTRACTION_LIMITS_H
#define _VANILLAPDF_CLI_EXTRACTION_LIMITS_H

#include <cstddef>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief How much work and memory a page may take.
 *
 * PDF has no such limits, but a file of a few kilobytes can ask for hours of work.
 * These are far above what real documents need, and only stop documents that are
 * damaged or made to do harm. What is left out is reported as a problem of the page.
 */
struct ExtractionLimits {
    // Forms can draw other forms. Each level takes up space on the stack.
    static constexpr std::size_t MAXIMUM_FORM_DEPTH = 32;

    // Twenty small forms that each draw the next one ten times would take forever. The
    // count stops small and unreadable forms, the total size of their content large ones.
    static constexpr std::size_t MAXIMUM_FORM_COUNT = 50000;
    static constexpr std::size_t MAXIMUM_FORM_CONTENT_SIZE = 64 * 1024 * 1024;

    // Graphics states saved at the same time. Real content saves a few dozen at most,
    // and any more are ignored without a report.
    static constexpr std::size_t MAXIMUM_STATE_DEPTH = 10000;

    // Compressed content can hold a thousand times more text than the size of the file.
    // Crowded real pages have around a hundred thousand characters.
    static constexpr std::size_t MAXIMUM_GLYPH_COUNT = 1000000;
    static constexpr std::size_t MAXIMUM_TEXT_LENGTH = 4000000;

    // The text of a single character code, which every use of it repeats. A CMap string
    // has at most 512 bytes. Longer text is cut off without a report.
    static constexpr std::size_t MAXIMUM_CHARACTER_TEXT_LENGTH = 256;

    // The widths a font lists one by one. There are at most 65536 characters, but a font
    // can refer to the same list of widths many times.
    static constexpr std::size_t MAXIMUM_WIDTH_COUNT = 1000000;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_EXTRACTION_LIMITS_H */
