#ifndef _VANILLAPDF_CLI_TEXT_RENDERER_H
#define _VANILLAPDF_CLI_TEXT_RENDERER_H

#include "text/content/graphics_state.h"
#include "text/content/matrix.h"
#include "text/content/page_text.h"
#include "text/fonts/font_base.h"

#include <string>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Places the characters of shown strings on the page.
 *
 * Keeps track of the text position, which the graphics state does not include.
 */
class TextRenderer {
public:
    struct Position {
        Matrix text_matrix;
        Matrix line_matrix;
    };

    explicit TextRenderer(PageText& output);

    const Position& GetPosition() const;
    void SetPosition(const Position& position);

    /**
     * @brief Sets the start of the current line, and moves there.
     */
    void SetLineMatrix(const Matrix& matrix);

    /**
     * @brief Moves to a new line, relative to the start of the current one.
     */
    void MoveLine(double x, double y);

    void ShowString(const GraphicsState& state, const std::string& data);

    /**
     * @brief Moves back along the line, by thousandths of the font size.
     */
    void MoveBack(const GraphicsState& state, double thousandths);

private:
    // Relative to the font size, see PlaceVertically
    static constexpr double VERTICAL_BASELINE = -0.3;

    static bool IsVertical(const GraphicsState& state);
    static double GetDistance(const GraphicsState& state, const FontGlyph& glyph);
    static void SetDirection(const Point& direction, TextGlyph& result);

    // Sets the position of a glyph that advances the text by a distance
    static void PlaceHorizontally(const GraphicsState& state, const Matrix& to_page, double distance,
        TextGlyph& result);
    static void PlaceVertically(const GraphicsState& state, const Matrix& to_page, double distance, TextGlyph& result);

    // Text scaled to nothing, or with coordinates that are not numbers
    static bool HasValidPosition(const TextGlyph& glyph);

    // Printer's marks and leftovers of cropped pages are not visible
    bool IsOnPage(const TextGlyph& glyph) const;

    void Advance(const GraphicsState& state, double distance);
    void AddGlyph(const GraphicsState& state, const FontGlyph& glyph, double distance);

    PageText& m_output;
    Position m_position;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_TEXT_RENDERER_H */
