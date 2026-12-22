#include "text/fonts/composite_font_metrics.h"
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

    auto advance = m_advances.find(cid.value());
    return advance != m_advances.end() ? advance->second : m_default_advance;
}

std::uint32_t CompositeFontMetrics::ToCID(double number) {
    auto limited = std::clamp(number, 0.0, static_cast<double>(MAXIMUM_CID));
    return static_cast<std::uint32_t>(limited);
}

void CompositeFontMetrics::LoadAdvances(ArrayObjectHandle* entries, size_type values_per_character) {
    auto size = ObjectUtils::GetArraySize(entries);
    size_type position = 0;

    while (position + 1 < size) {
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
        for (auto cid = first; cid <= last; cid++) {
            if (!SetAdvance(cid, advance)) {
                return;
            }
        }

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

        auto advance = ObjectUtils::GetArrayNumber(list, position.value(), 0);
        if (!SetAdvance(cid.value(), advance)) {
            return;
        }
    }
}

bool CompositeFontMetrics::SetAdvance(std::uint32_t cid, double advance) {
    if (m_assignment_count >= MAXIMUM_ASSIGNMENT_COUNT) {
        return false;
    }

    m_advances[cid] = advance;
    m_assignment_count += 1;
    return true;
}

} // text
} // cli
} // vanillapdf
