#ifndef _VANILLAPDF_CLI_COMPOSITE_FONT_METRICS_H
#define _VANILLAPDF_CLI_COMPOSITE_FONT_METRICS_H

#include <vanillapdf/c_vanillapdf_api.h>

#include <cstdint>
#include <optional>
#include <unordered_map>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief The glyph advances of a composite font, by character identifier.
 *
 * Depending on the writing mode these are widths, or vertical displacements.
 */
class CompositeFontMetrics {
public:
    CompositeFontMetrics(DictionaryObjectHandle* descendant_font, bool is_vertical);

    /**
     * @brief The advance in 1/1000 of the font size.
     */
    double GetAdvance(std::optional<std::uint32_t> cid) const;

private:
    static constexpr double DEFAULT_WIDTH = 1000;
    static constexpr double DEFAULT_VERTICAL_ADVANCE = -1000;
    static constexpr std::uint32_t MAXIMUM_CID = 0xFFFF;

    static std::uint32_t ToCID(double number);

    // Loads an array of "first [values...]" and "first last values" groups, with the
    // given count of values for each character. The first of them is the advance.
    void LoadAdvances(ArrayObjectHandle* entries, size_type values_per_character);
    void LoadList(ArrayObjectHandle* list, std::uint32_t first, size_type values_per_character);

    double m_default_advance = DEFAULT_WIDTH;
    std::unordered_map<std::uint32_t, double> m_advances;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_COMPOSITE_FONT_METRICS_H */
