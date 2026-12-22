#ifndef _VANILLAPDF_CLI_TEXT_GLYPH_H
#define _VANILLAPDF_CLI_TEXT_GLYPH_H

#include <memory>
#include <string>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief A decoded character with its position on the page.
 *
 * Coordinates are in points from the top left corner of the page as displayed,
 * y growing downwards.
 */
struct TextGlyph {
    std::u32string text;

    // The origin on the baseline
    double x = 0;
    double y = 0;

    // The distance to where the next character is expected
    double advance_x = 0;
    double advance_y = 0;

    // The writing direction as a unit vector: (1, 0) for horizontal text
    double direction_x = 1;
    double direction_y = 0;

    double font_size = 0;
    std::shared_ptr<const std::string> font_name;

    /**
     * @brief Whether the glyph consists of white space only.
     */
    bool IsBlank() const;

    bool HasSameDirection(const TextGlyph& other) const;

    /**
     * @brief The advance along the writing direction.
     */
    double GetAdvanceLength() const;

    /**
     * @brief The font size, limited so that it can be used as a unit.
     */
    double GetSize() const;

private:
    static constexpr double MINIMUM_SIZE = 0.01;
    static constexpr double SAME_DIRECTION_COSINE = 0.95;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_TEXT_GLYPH_H */
