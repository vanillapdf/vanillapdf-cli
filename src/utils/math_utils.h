#ifndef _VANILLAPDF_CLI_MATH_UTILS_H
#define _VANILLAPDF_CLI_MATH_UTILS_H

#include <cmath>
#include <limits>
#include <optional>
#include <type_traits>

namespace vanillapdf {
namespace cli {

/**
 * @brief Arithmetic on numbers that come from a document, and so can have any value.
 *
 * Gives no value where the result does not fit. The library throws in this case
 * (SafeAddition, SafeMultiply), but here a malformed entry is only skipped.
 */
class MathUtils {
public:
    template<typename T>
    static std::optional<T> SafeAdd(T number, T addend);

    template<typename T>
    static std::optional<T> SafeMultiply(T number, T multiplier);

    /**
     * @brief Converts a floating point number to an integer, dropping the fraction.
     */
    template<typename T>
    static std::optional<T> SafeTruncate(double value);
};

template<typename T>
std::optional<T> MathUtils::SafeAdd(T number, T addend) {
    static_assert(std::is_integral_v<T>, "Only integers overflow");

    // The limits are checked first, as a signed overflow is undefined behaviour
    if (addend > 0 && number > std::numeric_limits<T>::max() - addend) {
        return std::nullopt;
    }

    if constexpr (std::is_signed_v<T>) {
        if (addend < 0 && number < std::numeric_limits<T>::lowest() - addend) {
            return std::nullopt;
        }
    }

    return static_cast<T>(number + addend);
}

template<typename T>
std::optional<T> MathUtils::SafeMultiply(T number, T multiplier) {
    static_assert(std::is_unsigned_v<T>, "Not implemented for negative numbers");

    if (multiplier != 0 && number > std::numeric_limits<T>::max() / multiplier) {
        return std::nullopt;
    }

    return static_cast<T>(number * multiplier);
}

template<typename T>
std::optional<T> MathUtils::SafeTruncate(double value) {
    static_assert(std::is_integral_v<T>, "The result has to be an integer");

    // The highest integer may not be exact as a floating point number, but the power
    // of two after it is
    auto truncated = std::trunc(value);
    auto lowest = static_cast<double>(std::numeric_limits<T>::lowest());
    auto end = std::ldexp(1.0, std::numeric_limits<T>::digits);

    // Written so that a value that is not a number fails as well
    bool is_in_range = truncated >= lowest && truncated < end;
    if (!is_in_range) {
        return std::nullopt;
    }

    return static_cast<T>(truncated);
}

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_MATH_UTILS_H */
