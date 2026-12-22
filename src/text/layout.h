#ifndef _VANILLAPDF_CLI_LAYOUT_H
#define _VANILLAPDF_CLI_LAYOUT_H

#include <memory>
#include <string>
#include <vector>

namespace vanillapdf {
namespace cli {

// A decoded character with its position on the page. Coordinates are in points
// from the top left corner of the page as displayed, y growing downwards.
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
};

// A run of text on one line in one font, with its bounding box
struct TextSpan {
    std::string text;
    double x = 0;
    double y = 0;
    double width = 0;
    double height = 0;
    double font_size = 0;
    std::shared_ptr<const std::string> font_name;
};

// Drop glyphs drawn again at nearly the same place, which is how some producers
// imitate bold text and shadows
std::vector<TextGlyph> remove_duplicate_glyphs(const std::vector<TextGlyph>& glyphs);

// The text in the order it was drawn, one line of text per line
std::string format_reading_order(const std::vector<TextGlyph>& glyphs);

// The text arranged with spaces to resemble the page, keeping columns aligned
std::string format_physical_layout(const std::vector<TextGlyph>& glyphs);

// The text in the order it was drawn, as positioned runs
std::vector<TextSpan> build_spans(const std::vector<TextGlyph>& glyphs);

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_LAYOUT_H */
