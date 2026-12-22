#ifndef _VANILLAPDF_CLI_UNICODE_MAP_H
#define _VANILLAPDF_CLI_UNICODE_MAP_H

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Maps character codes to the text they stand for.
 */
class UnicodeMap {
public:
    // A CMap string has at most 512 bytes. Longer text is cut off, as every use of the
    // character would repeat it.
    static constexpr std::size_t MAXIMUM_TEXT_LENGTH = 256;

    void AddCharacter(std::uint32_t code, const std::u32string& text);

    /**
     * @brief Maps the codes from \p low to \p high to consecutive characters.
     *
     * Only the last character of the text counts up. Ranges that are empty or
     * have no text are ignored.
     */
    void AddRange(std::uint32_t low, std::uint32_t high, const std::u32string& first_text);

    std::optional<std::u32string> Find(std::uint32_t code) const;

private:
    struct Range {
        std::uint32_t high = 0;
        std::u32string first_text;
    };

    std::optional<std::u32string> FindInRanges(std::uint32_t code) const;

    std::unordered_map<std::uint32_t, std::u32string> m_characters;

    // By the lowest code
    std::map<std::uint32_t, Range> m_ranges;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_UNICODE_MAP_H */
