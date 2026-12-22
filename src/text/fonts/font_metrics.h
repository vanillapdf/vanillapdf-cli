#ifndef _VANILLAPDF_CLI_FONT_METRICS_H
#define _VANILLAPDF_CLI_FONT_METRICS_H

#include <cstddef>
#include <optional>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief The 14 standard fonts, with those that have the same widths merged.
 *
 * The Latin fonts are in the column order of LATIN_GLYPH_WIDTHS.
 */
enum class StandardFont {
    Courier,
    Helvetica,
    HelveticaBold,
    TimesRoman,
    TimesBold,
    TimesItalic,
    TimesBoldItalic,
    Symbol,
    ZapfDingbats,
};

/**
 * @brief Names and glyph widths of the standard fonts, which documents need not contain.
 */
class FontMetrics {
public:
    /**
     * @brief Drops the tag of a font subset: "ABCDEF+Times-Roman" is Times-Roman.
     */
    static std::string_view StripSubsetTag(std::string_view font_name);

    /**
     * @brief Recognizes a standard font by name.
     *
     * Includes the common metric-compatible names such as Arial,Bold or
     * TimesNewRomanPS-ItalicMT.
     */
    static std::optional<StandardFont> FindStandardFont(std::string_view font_name);

    /**
     * @brief The advance width of a glyph in 1/1000 of the font size.
     */
    static std::optional<double> GetGlyphWidth(StandardFont font, std::string_view glyph_name);

private:
    static constexpr std::size_t SUBSET_TAG_LENGTH = 6;

    static StandardFont SelectTimesVariant(bool is_bold, bool is_italic);
    static bool Contains(std::string_view text, std::string_view value);
    static bool StartsWith(std::string_view text, std::string_view prefix);

    // Binary search in a table sorted by glyph name
    template<typename Entry>
    static const Entry* FindEntry(const Entry* table, std::size_t size, std::string_view name);
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_FONT_METRICS_H */
