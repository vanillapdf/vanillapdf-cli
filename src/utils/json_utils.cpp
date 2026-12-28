#include "utils/json_utils.h"

#include <nlohmann/json.hpp>

namespace vanillapdf {
namespace cli {

std::string JSONUtils::Format(const nlohmann::ordered_json& value) {
    return value.dump(2, ' ', false, nlohmann::ordered_json::error_handler_t::replace);
}

std::string JSONUtils::FormatCompact(const nlohmann::ordered_json& value) {
    // A negative indentation stands for a single line
    return value.dump(-1, ' ', false, nlohmann::ordered_json::error_handler_t::replace);
}

nlohmann::ordered_json JSONUtils::FromOptional(const std::optional<std::string>& text) {
    if (!text.has_value()) {
        return nullptr;
    }

    return text.value();
}

} // cli
} // vanillapdf
