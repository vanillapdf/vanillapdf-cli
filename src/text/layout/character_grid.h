#ifndef _VANILLAPDF_CLI_CHARACTER_GRID_H
#define _VANILLAPDF_CLI_CHARACTER_GRID_H

#include "text/layout/text_segment.h"

#include <cstddef>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Converts positions on the page to columns of monospaced text.
 */
class CharacterGrid {
public:
    /**
     * @brief Chooses the grid that suits the segments, of which there must be at least one.
     */
    explicit CharacterGrid(const std::vector<TextSegment>& segments);

    /**
     * @brief The column a segment starts at.
     */
    std::size_t GetColumn(const TextSegment& segment) const;

private:
    // The characters of a line of text are never narrower than this part of the font
    // size on average
    static constexpr double MINIMUM_RELATIVE_WIDTH = 0.25;

    // In points, for pages with hardly anything but tiny print
    static constexpr double MINIMUM_WIDTH = 1.5;

    // The part of the text that may be denser than the grid
    static constexpr double DENSE_TEXT_RATIO = 0.1;

    // A wider line can only come from broken coordinates
    static constexpr double MAXIMUM_COLUMN = 1000;

    static double FindMargin(const std::vector<TextSegment>& segments);
    static double FindMedianSize(std::vector<TextSegment> segments);
    static double FindCharacterWidth(std::vector<TextSegment> segments);
    static double CountCharacters(const std::vector<TextSegment>& segments);

    double m_margin = 0;
    double m_character_width = MINIMUM_WIDTH;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CHARACTER_GRID_H */
