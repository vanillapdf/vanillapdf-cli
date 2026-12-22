#include "text/fonts/cff_charset.h"
#include "text/fonts/byte_reader.h"
#include "utils/math_utils.h"

namespace vanillapdf {
namespace cli {
namespace text {

CFFCharset::CFFCharset(std::string_view data, std::size_t offset, std::size_t glyph_count)
    : m_glyph_count(glyph_count) {
    if (offset == OFFSET_ISO_ADOBE) {
        AddRange(1, LAST_ISO_ADOBE_STRING);
        return;
    }

    // The predefined expert character sets are not used by fonts for text
    if (offset > LAST_PREDEFINED_OFFSET) {
        ReadTable(data, offset);
    }
}

std::optional<std::size_t> CFFCharset::GetStringNumber(std::size_t glyph) const {
    if (m_string_numbers.size() <= glyph) {
        return std::nullopt;
    }

    return m_string_numbers[glyph];
}

void CFFCharset::AddRange(std::size_t first, std::size_t count) {
    for (std::size_t i = 0; i < count && m_string_numbers.size() < m_glyph_count; i++) {
        auto string_number = MathUtils::SafeAdd(first, i);
        if (!string_number.has_value()) {
            return;
        }

        m_string_numbers.push_back(string_number.value());
    }
}

void CFFCharset::ReadTable(std::string_view data, std::size_t offset) {
    ByteReader reader(data, offset);
    auto format = reader.Read(1);
    if (format > LAST_FORMAT) {
        return;
    }

    while (m_string_numbers.size() < m_glyph_count && !reader.HasFailed()) {
        auto first = reader.Read(2);
        std::size_t count = 1;
        if (format != FORMAT_LIST) {
            count += reader.Read(format);
        }

        AddRange(first, count);
    }
}

} // text
} // cli
} // vanillapdf
