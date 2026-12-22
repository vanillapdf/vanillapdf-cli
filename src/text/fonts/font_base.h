#ifndef _VANILLAPDF_CLI_FONT_BASE_H
#define _VANILLAPDF_CLI_FONT_BASE_H

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief A character of a shown string.
 *
 * Distances are in text space units, that is relative to a font size of 1.
 */
struct FontGlyph {
    std::u32string text;

    // The displacement to the next glyph: horizontal, or vertical for fonts with
    // vertical writing
    double advance = 0;

    // Word spacing applies to the single byte code 32 only
    bool is_word_space = false;

    // No Unicode value is known, and the text is a replacement character
    bool is_unmapped = false;
};

/**
 * @brief Decodes strings shown in a font to Unicode and measures them.
 */
class FontBase {
public:
    virtual ~FontBase() = default;

    /**
     * @brief Decodes the character at a position of a shown string, and moves past it.
     *
     * The position must be within the string. It always moves by at least one byte.
     */
    virtual FontGlyph DecodeNext(std::string_view data, std::size_t& position) const = 0;

    virtual bool IsVertical() const = 0;

    /**
     * @brief The height of the glyphs at font size 1.
     *
     * Differs from 1 for Type3 fonts, which have a coordinate system of their own.
     */
    virtual double GetHeight() const = 0;

    /**
     * @brief The font name without a subset tag.
     */
    virtual std::shared_ptr<const std::string> GetName() const = 0;

    /**
     * @brief What is wrong with the font, if its text can be affected.
     */
    virtual std::optional<std::string> GetProblem() const = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_FONT_BASE_H */
