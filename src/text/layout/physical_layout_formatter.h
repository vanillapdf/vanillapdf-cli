#ifndef _VANILLAPDF_CLI_PHYSICAL_LAYOUT_FORMATTER_H
#define _VANILLAPDF_CLI_PHYSICAL_LAYOUT_FORMATTER_H

#include "text/layout/character_grid.h"
#include "text/layout/text_formatter_base.h"
#include "text/layout/text_row.h"

#include <cstddef>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Arranges the text with spaces to resemble the page, keeping columns aligned.
 */
class PhysicalLayoutFormatter : public TextFormatterBase {
public:
    std::string Format(const std::vector<TextGlyph>& glyphs) const override;

private:
    static constexpr double MAXIMUM_BLANK_LINES = 2;

    // Glyphs with one writing direction, laid out independently of the others
    using DirectionGroup = std::vector<TextGlyph>;

    // The main text comes first, rotated notes after it
    static std::vector<DirectionGroup> GroupByDirection(const std::vector<TextGlyph>& glyphs);

    static std::string FormatGroup(const DirectionGroup& group);
    static std::string FormatRow(const TextRow& row, const CharacterGrid& grid);
    static std::size_t CountBlankLines(const TextRow& previous, const TextRow& next);

    // Whether there is a space between two segments the grid has no room for
    static bool IsSeparated(const TextSegment& left, const TextSegment& right);
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_PHYSICAL_LAYOUT_FORMATTER_H */
