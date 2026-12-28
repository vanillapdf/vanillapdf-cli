#ifndef _VANILLAPDF_CLI_TEXT_STRING_UTILS_H
#define _VANILLAPDF_CLI_TEXT_STRING_UTILS_H

#include "utils/handle_guard.h"

#include <optional>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {

/**
 * @brief Writes PDF text strings. The opposite of to_string_utf8.
 */
class TextStringUtils {
public:
    /**
     * @brief Creates a text string from UTF-8.
     *
     * It is written in PDFDocEncoding when that has all the characters, otherwise in
     * UTF-16BE. Throws PdfException when the text is not valid UTF-8.
     */
    static LiteralStringObjectGuard CreateString(std::string_view text);

private:
    // Returns no value when PDFDocEncoding does not have the character
    static std::optional<char> FindPDFDocByte(char32_t code_point);

    // Returns no value when the text cannot be written in PDFDocEncoding
    static std::optional<std::string> EncodePDFDoc(std::u32string_view text);

    static std::string EncodeUTF16(std::u32string_view text);
};

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_TEXT_STRING_UTILS_H */
