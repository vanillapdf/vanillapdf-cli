#include "text/fonts/composite_font_metrics.h"
#include "text/extraction_limits.h"
#include "utils/math_utils.h"
#include "utils/object_utils.h"

#include <algorithm>

namespace vanillapdf {
namespace cli {
namespace text {

CompositeFontMetrics::CompositeFontMetrics(DictionaryObjectHandle* descendant_font, bool is_vertical) {
    if (!is_vertical) {
        auto widths = ObjectUtils::FindArray(descendant_font, "W");
        m_default_advance = ObjectUtils::FindNumber(descendant_font, "DW").value_or(DEFAULT_WIDTH);
        LoadAdvances(widths, 1);
        return;
    }

    // The two other numbers are the position of the vertical origin, which does not
    // matter for text
    auto defaults = ObjectUtils::FindArray(descendant_font, "DW2");
    auto advances = ObjectUtils::FindArray(descendant_font, "W2");
    m_default_advance = ObjectUtils::GetArrayNumber(defaults, 1, DEFAULT_VERTICAL_ADVANCE);
    LoadAdvances(advances, 3);
}

double CompositeFontMetrics::GetAdvance(std::optional<std::uint32_t> cid) const {
    if (!cid.has_value()) {
        return m_default_advance;
    }

    return m_advances.Find(cid.value()).value_or(m_default_advance);
}

bool CompositeFontMetrics::HasExcessiveWidths() const {
    return m_has_excessive_widths;
}

std::uint32_t CompositeFontMetrics::ToCID(double number) {
    auto limited = std::clamp(number, 0.0, static_cast<double>(MAXIMUM_CID));
    return static_cast<std::uint32_t>(limited);
}

void CompositeFontMetrics::LoadAdvances(ArrayObjectHandle* entries, size_type values_per_character) {
    auto size = ObjectUtils::GetArraySize(entries);
    size_type position = 0;

    while (position + 1 < size && !m_has_excessive_widths) {
        auto first = ToCID(ObjectUtils::GetArrayNumber(entries, position, 0));
        auto second = ObjectUtils::GetArrayItem(entries, position + 1);
        auto list = ObjectUtils::ToArray(second);

        if (list) {
            LoadList(list, first, values_per_character);
            position += 2;
            continue;
        }

        auto last = ToCID(ObjectUtils::ToNumber(second).value_or(0));
        auto advance = ObjectUtils::GetArrayNumber(entries, position + 2, 0);
        m_advances.SetRange(first, last, advance);
        position += 2 + values_per_character;
    }
}

void CompositeFontMetrics::LoadList(ArrayObjectHandle* list, std::uint32_t first,
    size_type values_per_character) {
    auto count = ObjectUtils::GetArraySize(list) / values_per_character;
    auto limited_count = std::min<size_type>(count, MAXIMUM_CID + 1);

    for (size_type i = 0; i < limited_count; i++) {
        auto cid = MathUtils::SafeAdd(first, static_cast<std::uint32_t>(i));
        auto position = MathUtils::SafeMultiply(i, values_per_character);
        if (!cid.has_value() || !position.has_value()) {
            return;
        }

        if (m_width_count >= ExtractionLimits::MAXIMUM_WIDTH_COUNT) {
            m_has_excessive_widths = true;
            return;
        }

        auto advance = ObjectUtils::GetArrayNumber(list, position.value(), 0);
        m_advances.SetRange(cid.value(), cid.value(), advance);
        m_width_count += 1;
    }
}

} // text
} // cli
} // vanillapdf
