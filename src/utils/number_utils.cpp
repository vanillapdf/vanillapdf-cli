#include "utils/number_utils.h"

#include <charconv>
#include <system_error>

namespace vanillapdf {
namespace cli {

std::optional<int> NumberUtils::ParseLeadingInteger(std::string_view text, int base) {
    if (base < MINIMUM_BASE || base > MAXIMUM_BASE) {
        return std::nullopt;
    }

    // from_chars accepts a minus sign, but no plus sign
    bool has_plus_sign = text.substr(0, 1) == "+";
    if (has_plus_sign) {
        text.remove_prefix(1);
    }

    // Two signs are not a number
    if (has_plus_sign && text.substr(0, 1) == "-") {
        return std::nullopt;
    }

    int result = 0;
    const char* end = text.data() + text.size();
    auto parse_result = std::from_chars(text.data(), end, result, base);
    if (parse_result.ec != std::errc()) {
        return std::nullopt;
    }

    return result;
}

std::optional<std::uint32_t> NumberUtils::ParseHexadecimal(std::string_view digits) {
    std::uint32_t result = 0;
    const char* end = digits.data() + digits.size();
    auto parse_result = std::from_chars(digits.data(), end, result, 16);

    // All of the text has to be digits
    if (parse_result.ec != std::errc() || parse_result.ptr != end) {
        return std::nullopt;
    }

    return result;
}

} // cli
} // vanillapdf
