#ifndef _VANILLAPDF_CLI_CODESPACE_H
#define _VANILLAPDF_CLI_CODESPACE_H

#include "text/fonts/character_code.h"

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief The codes that are valid in a CMap, which tell how long each code is.
 */
class Codespace {
public:
    /**
     * @brief Adds the codes between two of the same length. Others are ignored.
     */
    void AddRange(const CharacterCode& low, const CharacterCode& high);

    /**
     * @brief Reads the code at \p position and advances \p position past it.
     *
     * At least one byte must be available. Bytes that are not a valid code are
     * skipped as one code.
     */
    CharacterCode ReadCode(std::string_view data, std::size_t& position) const;

    bool Contains(const CharacterCode& code) const;

private:
    struct Range {
        std::size_t length = 0;
        std::uint32_t low = 0;
        std::uint32_t high = 0;

        bool Contains(const CharacterCode& code) const;
    };

    // The code length assumed when no ranges are given at all
    static constexpr std::size_t DEFAULT_LENGTH = 2;

    std::size_t GetShortestLength() const;

    std::vector<Range> m_ranges;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CODESPACE_H */
