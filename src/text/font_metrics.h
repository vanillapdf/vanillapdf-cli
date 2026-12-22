#ifndef _VANILLAPDF_CLI_FONT_METRICS_H
#define _VANILLAPDF_CLI_FONT_METRICS_H

#include <optional>
#include <string_view>

namespace vanillapdf {
namespace cli {

// The 14 standard fonts, with those that have the same widths merged. The Latin
// fonts are in the column order of LATIN_GLYPH_WIDTHS.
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

// Drop the tag of a font subset: "ABCDEF+Times-Roman" is Times-Roman
std::string_view strip_subset_tag(std::string_view font_name);

// Recognize a standard font by name, including the common metric-compatible
// names such as Arial,Bold or TimesNewRomanPS-ItalicMT
std::optional<StandardFont> find_standard_font(std::string_view font_name);

// The advance width of a glyph in 1/1000 of the font size
std::optional<double> standard_glyph_width(StandardFont font, std::string_view glyph_name);

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_FONT_METRICS_H */
