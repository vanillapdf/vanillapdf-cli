#include "text/fonts/unicode_map.h"
#include "text/extraction_limits.h"
#include "utils/math_utils.h"

#include <iterator>

namespace vanillapdf {
namespace cli {
namespace text {

void UnicodeMap::AddCharacter(std::uint32_t code, const std::u32string& text) {
    m_characters[code] = text.substr(0, ExtractionLimits::MAXIMUM_CHARACTER_TEXT_LENGTH);
}

void UnicodeMap::AddRange(std::uint32_t low, std::uint32_t high, const std::u32string& first_text) {
    if (low > high || first_text.empty()) {
        return;
    }

    Range range;
    range.high = high;
    range.first_text = first_text.substr(0, ExtractionLimits::MAXIMUM_CHARACTER_TEXT_LENGTH);
    m_ranges[low] = range;
}

std::optional<std::u32string> UnicodeMap::Find(std::uint32_t code) const {
    // A character listed on its own takes precedence over ranges
    auto character = m_characters.find(code);
    if (character != m_characters.end()) {
        return character->second;
    }

    return FindInRanges(code);
}

std::optional<std::u32string> UnicodeMap::FindInRanges(std::uint32_t code) const {
    // The range that can contain the code is the last one that does not start after it
    auto next_range = m_ranges.upper_bound(code);
    if (next_range == m_ranges.begin()) {
        return std::nullopt;
    }

    const auto& [low, range] = *std::prev(next_range);
    if (code > range.high) {
        return std::nullopt;
    }

    // Count up the last character by the position within the range
    auto text = range.first_text;
    auto first_character = static_cast<std::uint32_t>(text.back());
    auto character = MathUtils::SafeAdd<std::uint32_t>(first_character, code - low);
    if (!character.has_value()) {
        return std::nullopt;
    }

    text.back() = static_cast<char32_t>(character.value());
    return text;
}

} // text
} // cli
} // vanillapdf
