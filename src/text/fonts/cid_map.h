#ifndef _VANILLAPDF_CLI_CID_MAP_H
#define _VANILLAPDF_CLI_CID_MAP_H

#include <cstdint>
#include <map>
#include <optional>
#include <unordered_map>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Maps character codes to character identifiers (CIDs), which select a glyph.
 */
class CIDMap {
public:
    void AddCharacter(std::uint32_t code, std::uint32_t cid);

    /**
     * @brief Maps the codes from \p low to \p high to consecutive identifiers.
     *
     * Empty ranges are ignored.
     */
    void AddRange(std::uint32_t low, std::uint32_t high, std::uint32_t first_cid);

    std::optional<std::uint32_t> Find(std::uint32_t code) const;

private:
    struct Range {
        std::uint32_t high = 0;
        std::uint32_t first_cid = 0;
    };

    std::optional<std::uint32_t> FindInRanges(std::uint32_t code) const;

    std::unordered_map<std::uint32_t, std::uint32_t> m_characters;

    // By the lowest code
    std::map<std::uint32_t, Range> m_ranges;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CID_MAP_H */
