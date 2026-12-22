#ifndef _VANILLAPDF_CLI_PREDEFINED_CMAPS_H
#define _VANILLAPDF_CLI_PREDEFINED_CMAPS_H

#include "text/fonts/cmap.h"
#include "text/fonts/codespace.h"

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief The CMaps of ISO 32000 9.7.5.2, which documents refer to by name.
 *
 * Shown strings can be split into codes for all of them, which is enough for fonts
 * that have a ToUnicode map too. Only the Identity ones map codes to character
 * identifiers.
 */
class PredefinedCMaps {
public:
    /**
     * @brief Unknown names give a CMap with codes of two bytes.
     */
    static CMap Create(std::string_view name);

private:
    static bool IsVertical(std::string_view name);
    static bool IsUTF16(std::string_view name);
    static bool IsIdentity(std::string_view name);
    static bool IsShiftJIS(std::string_view name);
    static bool IsTraditionalChineseEUC(std::string_view name);

    // Character sets with one byte for ASCII and two bytes for everything else
    static bool IsMixedWidth(std::string_view name);

    static void AddCodespace(std::string_view name, Codespace& codespace);
    static void AddShiftJISCodespace(Codespace& codespace);
    static void AddTraditionalChineseEUCCodespace(Codespace& codespace);
    static void AddMixedWidthCodespace(Codespace& codespace);
    static void AddTwoByteCodespace(Codespace& codespace);

    static void AddRange(Codespace& codespace, std::size_t length, std::uint32_t low, std::uint32_t high);
    static bool Contains(std::string_view text, std::string_view value);
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_PREDEFINED_CMAPS_H */
