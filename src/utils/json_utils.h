#ifndef _VANILLAPDF_CLI_JSON_UTILS_H
#define _VANILLAPDF_CLI_JSON_UTILS_H

#include <nlohmann/json_fwd.hpp>

#include <optional>
#include <string>

namespace vanillapdf {
namespace cli {

/**
 * @brief The JSON output of all commands.
 *
 * Use nlohmann::ordered_json for the values, as nlohmann::json sorts the keys by name.
 */
class JSONUtils {
public:
    /**
     * @brief Formats a value with line breaks and indentation.
     *
     * Bytes that are not valid UTF-8 are replaced by U+FFFD. The default of the library is
     * to throw, but text and file names can contain anything.
     */
    static std::string Format(const nlohmann::ordered_json& value);

    /**
     * @brief The same on a single line, for output with a lot of values.
     */
    static std::string FormatCompact(const nlohmann::ordered_json& value);

    /**
     * @brief The text, or null when there is none.
     */
    static nlohmann::ordered_json FromOptional(const std::optional<std::string>& text);
};

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_JSON_UTILS_H */
