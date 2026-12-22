#include "text/fonts/codespace.h"

#include <algorithm>

namespace vanillapdf {
namespace cli {
namespace text {

void Codespace::AddRange(const CharacterCode& low, const CharacterCode& high) {
    if (low.length != high.length) {
        return;
    }

    Range range;
    range.length = low.length;
    range.low = low.value;
    range.high = high.value;
    m_ranges.push_back(range);
}

CharacterCode Codespace::ReadCode(std::string_view data, std::size_t& position) const {
    auto available = data.substr(position);

    // Try the shortest code first, and add bytes until it is a valid one
    auto longest = std::min(available.size(), CharacterCode::MAXIMUM_LENGTH);
    for (std::size_t length = 1; length <= longest; length++) {
        auto bytes = available.substr(0, length);
        auto code = CharacterCode::FromBytes(bytes);
        if (code.has_value() && Contains(code.value())) {
            position += length;
            return code.value();
        }
    }

    // Not a valid code: skip as many bytes as the shortest code has
    auto skipped_length = std::min(GetShortestLength(), available.size());
    auto skipped_bytes = available.substr(0, skipped_length);
    position += skipped_length;
    return CharacterCode::FromBytes(skipped_bytes).value_or(CharacterCode());
}

bool Codespace::Contains(const CharacterCode& code) const {
    return std::any_of(m_ranges.begin(), m_ranges.end(),
        [&](const Range& range) { return range.Contains(code); });
}

// A CMap without any ranges is malformed, and nearly always meant for two byte codes
std::size_t Codespace::GetShortestLength() const {
    if (m_ranges.empty()) {
        return DEFAULT_LENGTH;
    }

    auto shortest = std::min_element(m_ranges.begin(), m_ranges.end(),
        [](const Range& left, const Range& right) { return left.length < right.length; });
    return shortest->length;
}

// A range is a rectangle rather than an interval: every byte of the code has to be
// between the bytes at the same position of the two limits
bool Codespace::Range::Contains(const CharacterCode& code) const {
    if (code.length != length) {
        return false;
    }

    for (std::size_t i = 0; i < length; i++) {
        auto shift = 8 * i;
        auto byte = (code.value >> shift) & 0xFF;
        auto low_byte = (low >> shift) & 0xFF;
        auto high_byte = (high >> shift) & 0xFF;
        if (byte < low_byte || byte > high_byte) {
            return false;
        }
    }

    return true;
}

} // text
} // cli
} // vanillapdf
