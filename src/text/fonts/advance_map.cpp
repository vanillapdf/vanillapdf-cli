#include "text/fonts/advance_map.h"
#include "utils/math_utils.h"

#include <iterator>

namespace vanillapdf {
namespace cli {
namespace text {

void AdvanceMap::SetRange(std::uint32_t low, std::uint32_t high, double advance) {
    if (low > high) {
        return;
    }

    // What follows the new range keeps its value. Nothing follows the last character.
    auto next = MathUtils::SafeAdd<std::uint32_t>(high, 1);
    if (next.has_value()) {
        auto next_advance = Find(next.value());
        m_ranges[next.value()] = next_advance;
    }

    // Ranges that start within the new one are replaced by it
    auto first_replaced = m_ranges.lower_bound(low);
    auto first_kept = m_ranges.upper_bound(high);
    m_ranges.erase(first_replaced, first_kept);
    m_ranges[low] = advance;
}

std::optional<double> AdvanceMap::Find(std::uint32_t cid) const {
    auto next_range = m_ranges.upper_bound(cid);
    if (next_range == m_ranges.begin()) {
        return std::nullopt;
    }

    return std::prev(next_range)->second;
}

} // text
} // cli
} // vanillapdf
