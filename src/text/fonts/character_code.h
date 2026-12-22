#ifndef _VANILLAPDF_CLI_CHARACTER_CODE_H
#define _VANILLAPDF_CLI_CHARACTER_CODE_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief A character code of a shown string.
 */
struct CharacterCode {
    static constexpr std::size_t MAXIMUM_LENGTH = 4;

    std::uint32_t value = 0;

    // In bytes. Codes of the same value and a different length are not the same.
    std::size_t length = 1;

    /**
     * @brief The code written as big-endian bytes.
     *
     * Gives no value unless there are 1 to MAXIMUM_LENGTH bytes.
     */
    static std::optional<CharacterCode> FromBytes(std::string_view bytes);
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CHARACTER_CODE_H */
