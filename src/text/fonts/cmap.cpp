#include "text/fonts/cmap.h"
#include "utils/unicode_utils.h"

namespace vanillapdf {
namespace cli {
namespace text {

Codespace& CMap::GetCodespace() {
    return m_codespace;
}

UnicodeMap& CMap::GetUnicodeMap() {
    return m_unicode_map;
}

CIDMap& CMap::GetCIDMap() {
    return m_cid_map;
}

CharacterCode CMap::ReadCode(std::string_view data, std::size_t& position) const {
    if (m_utf16) {
        return ReadUTF16Code(data, position);
    }

    return m_codespace.ReadCode(data, position);
}

CharacterCode CMap::ReadUTF16Code(std::string_view data, std::size_t& position) {
    CharacterCode result;

    // Without a second byte there is no character to read
    if (data.size() - position < 2) {
        position = data.size();
        return result;
    }

    // Characters outside the basic plane take up two units of two bytes
    auto start = position;
    auto code_point = UnicodeUtils::ReadUTF16CodePoint(data, position);
    result.value = static_cast<std::uint32_t>(code_point);
    result.length = position - start;
    return result;
}

std::optional<std::u32string> CMap::FindUnicode(std::uint32_t code) const {
    return m_unicode_map.Find(code);
}

std::optional<std::uint32_t> CMap::FindCID(std::uint32_t code) const {
    return m_cid_map.Find(code);
}

bool CMap::IsUTF16() const {
    return m_utf16;
}

void CMap::SetUTF16(bool utf16) {
    m_utf16 = utf16;
}

bool CMap::IsVertical() const {
    return m_vertical;
}

void CMap::SetVertical(bool vertical) {
    m_vertical = vertical;
}

} // text
} // cli
} // vanillapdf
