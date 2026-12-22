#include "text/fonts/cid_map.h"
#include "utils/math_utils.h"

#include <iterator>

namespace vanillapdf {
namespace cli {
namespace text {

void CIDMap::AddCharacter(std::uint32_t code, std::uint32_t cid) {
    m_characters[code] = cid;
}

void CIDMap::AddRange(std::uint32_t low, std::uint32_t high, std::uint32_t first_cid) {
    if (low > high) {
        return;
    }

    Range range;
    range.high = high;
    range.first_cid = first_cid;
    m_ranges[low] = range;
}

std::optional<std::uint32_t> CIDMap::Find(std::uint32_t code) const {
    // A character listed on its own takes precedence over ranges
    auto character = m_characters.find(code);
    if (character != m_characters.end()) {
        return character->second;
    }

    return FindInRanges(code);
}

std::optional<std::uint32_t> CIDMap::FindInRanges(std::uint32_t code) const {
    // The range that can contain the code is the last one that does not start after it
    auto next_range = m_ranges.upper_bound(code);
    if (next_range == m_ranges.begin()) {
        return std::nullopt;
    }

    const auto& [low, range] = *std::prev(next_range);
    if (code > range.high) {
        return std::nullopt;
    }

    // Identifiers count up together with the codes
    return MathUtils::SafeAdd<std::uint32_t>(range.first_cid, code - low);
}

} // text
} // cli
} // vanillapdf
