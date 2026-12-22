#ifndef _VANILLAPDF_CLI_CMAP_H
#define _VANILLAPDF_CLI_CMAP_H

#include "text/fonts/character_code.h"
#include "text/fonts/cid_map.h"
#include "text/fonts/codespace.h"
#include "text/fonts/unicode_map.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief A character map.
 *
 * Either the /ToUnicode map of a font (codes to Unicode) or the /Encoding of a
 * composite font (codes to character identifiers). CMapParser reads one from a
 * document, and PredefinedCMaps has those known by name.
 */
class CMap {
public:
    Codespace& GetCodespace();
    UnicodeMap& GetUnicodeMap();
    CIDMap& GetCIDMap();

    /**
     * @brief Reads the code at \p position and advances \p position past it.
     *
     * At least one byte must be available.
     */
    CharacterCode ReadCode(std::string_view data, std::size_t& position) const;

    std::optional<std::u32string> FindUnicode(std::uint32_t code) const;
    std::optional<std::uint32_t> FindCID(std::uint32_t code) const;

    /**
     * @brief Codes are UTF-16BE characters, and not split by the codespace.
     */
    bool IsUTF16() const;
    void SetUTF16(bool utf16);

    /**
     * @brief The text is written from top to bottom.
     */
    bool IsVertical() const;
    void SetVertical(bool vertical);

private:
    static CharacterCode ReadUTF16Code(std::string_view data, std::size_t& position);

    Codespace m_codespace;
    UnicodeMap m_unicode_map;
    CIDMap m_cid_map;
    bool m_utf16 = false;
    bool m_vertical = false;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CMAP_H */
