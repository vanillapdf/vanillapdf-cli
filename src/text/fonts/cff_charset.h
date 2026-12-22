#ifndef _VANILLAPDF_CLI_CFF_CHARSET_H
#define _VANILLAPDF_CLI_CFF_CHARSET_H

#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief The names of the glyphs of a CFF font, given as string numbers.
 */
class CFFCharset {
public:
    CFFCharset(std::string_view data, std::size_t offset, std::size_t glyph_count);

    /**
     * @brief The number of the string that names a glyph.
     */
    std::optional<std::size_t> GetStringNumber(std::size_t glyph) const;

private:
    // Offsets with a predefined meaning
    static constexpr std::size_t OFFSET_ISO_ADOBE = 0;
    static constexpr std::size_t LAST_PREDEFINED_OFFSET = 2;

    static constexpr std::size_t LAST_ISO_ADOBE_STRING = 228;

    // The formats with ranges are numbered by the size of the range length
    static constexpr std::size_t FORMAT_LIST = 0;
    static constexpr std::size_t LAST_FORMAT = 2;

    void AddRange(std::size_t first, std::size_t count);
    void ReadTable(std::string_view data, std::size_t offset);

    std::size_t m_glyph_count = 0;

    // Glyph 0 is .notdef and not listed in the font
    std::vector<std::size_t> m_string_numbers = std::vector<std::size_t>(1, 0);
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CFF_CHARSET_H */
