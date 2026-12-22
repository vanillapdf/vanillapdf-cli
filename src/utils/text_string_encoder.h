#ifndef _VANILLAPDF_CLI_TEXT_STRING_ENCODER_H
#define _VANILLAPDF_CLI_TEXT_STRING_ENCODER_H

#include "utils/handle_guard.h"

#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {

/**
 * @brief Writes PDF text strings. The opposite of to_string_utf8.
 */
class TextStringEncoder {
public:
    TextStringEncoder();

    /**
     * @brief Creates a text string from UTF-8.
     *
     * It is written in PDFDocEncoding when that has all the characters, otherwise in
     * UTF-16BE. Throws PdfException when the text is not valid UTF-8.
     */
    LiteralStringObjectGuard CreateString(std::string_view text) const;

private:
    // The bytes of PDFDocEncoding by their character
    std::map<char32_t, char> m_pdf_doc_encoding;

    // Returns no value when the text cannot be written in PDFDocEncoding
    std::optional<std::string> EncodePDFDoc(std::u32string_view text) const;

    static std::string EncodeUTF16(std::u32string_view text);
};

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_TEXT_STRING_ENCODER_H */
