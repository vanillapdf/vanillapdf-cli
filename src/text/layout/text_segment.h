#ifndef _VANILLAPDF_CLI_TEXT_SEGMENT_H
#define _VANILLAPDF_CLI_TEXT_SEGMENT_H

#include <string>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Text on one line without a wide gap.
 *
 * Positions are along the writing direction and across it, which for horizontal
 * text are x and y.
 */
struct TextSegment {
    std::u32string text;
    double start = 0;
    double end = 0;
    double baseline = 0;
    double size = 0;

    double GetCharacterWidth() const {
        return (end - start) / static_cast<double>(text.size());
    }
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_TEXT_SEGMENT_H */
