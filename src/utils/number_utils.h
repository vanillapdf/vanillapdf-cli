#ifndef _VANILLAPDF_CLI_NUMBER_UTILS_H
#define _VANILLAPDF_CLI_NUMBER_UTILS_H

#include <cstdint>
#include <optional>
#include <string_view>

namespace vanillapdf {
namespace cli {

/**
 * @brief Parses numbers written as text.
 *
 * Gives no value for text that is not a number, or one that is out of range.
 */
class NumberUtils {
public:
    static constexpr int MINIMUM_BASE = 2;
    static constexpr int MAXIMUM_BASE = 36;

    /**
     * @brief Parses the integer at the start of the text, ignoring what follows it.
     */
    static std::optional<int> ParseLeadingInteger(std::string_view text, int base = 10);

    /**
     * @brief Parses text that consists of hexadecimal digits only.
     */
    static std::optional<std::uint32_t> ParseHexadecimal(std::string_view digits);
};

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_NUMBER_UTILS_H */
