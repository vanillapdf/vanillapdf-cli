#include "text/fonts/character_code.h"

namespace vanillapdf {
namespace cli {
namespace text {

std::optional<CharacterCode> CharacterCode::FromBytes(std::string_view bytes) {
    // More bytes would not fit the value
    if (bytes.empty() || bytes.size() > MAXIMUM_LENGTH) {
        return std::nullopt;
    }

    CharacterCode result;
    result.length = bytes.size();
    for (char byte : bytes) {
        result.value = (result.value << 8) | static_cast<std::uint8_t>(byte);
    }

    return result;
}

} // text
} // cli
} // vanillapdf
