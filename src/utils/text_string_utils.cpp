#include "utils/text_string_utils.h"
#include "utils/error.h"
#include "utils/unicode_utils.h"

#include <cstdint>

namespace vanillapdf {
namespace cli {

LiteralStringObjectGuard TextStringUtils::CreateString(std::string_view text) {
    auto decoded = UnicodeUtils::DecodeUTF8(text);
    if (!decoded.has_value()) {
        throw PdfException(VANILLAPDF_ERROR_PARAMETER_VALUE, "The text is not valid UTF-8");
    }

    auto encoded = EncodePDFDoc(decoded.value());
    if (!encoded.has_value()) {
        encoded = EncodeUTF16(decoded.value());
    }

    BufferGuard buffer;
    THROW_IF_NOT_SUCCESS(Buffer_CreateFromData(encoded->data(), encoded->size(), buffer.out()),
        "Failed to create string data");

    LiteralStringObjectGuard result;
    THROW_IF_NOT_SUCCESS(LiteralStringObject_CreateFromDecodedBuffer(buffer, result.out()),
        "Failed to create string value");

    return result;
}

std::optional<char> TextStringUtils::FindPDFDocByte(char32_t code_point) {
    // Bytes that stand for no character are read as the replacement character
    if (code_point == UnicodeUtils::REPLACEMENT_CHARACTER) {
        return std::nullopt;
    }

    // The library only maps bytes to characters, so look for the byte that gives this one
    for (int i = 0; i <= 0xFF; i++) {
        auto encoded_byte = static_cast<uint8_t>(i);
        uint32_t decoded = 0;
        THROW_IF_NOT_SUCCESS(TextStringEncoding_PDFDocEncodingByteToUnicode(encoded_byte, &decoded),
            "Failed to read PDFDocEncoding");

        if (decoded == code_point) {
            return static_cast<char>(encoded_byte);
        }
    }

    return std::nullopt;
}

std::optional<std::string> TextStringUtils::EncodePDFDoc(std::u32string_view text) {
    std::string result;

    for (auto code_point : text) {
        auto encoded_byte = FindPDFDocByte(code_point);
        if (!encoded_byte.has_value()) {
            return std::nullopt;
        }

        result.push_back(encoded_byte.value());
    }

    // Text that starts like a byte order mark would be read in another encoding
    TextStringEncodingType detected = TextStringEncodingType_Undefined;
    THROW_IF_NOT_SUCCESS(TextStringEncoding_Detect(result.data(), result.size(), &detected),
        "Failed to detect string encoding");
    if (detected != TextStringEncodingType_PDFDocEncoding) {
        return std::nullopt;
    }

    return result;
}

std::string TextStringUtils::EncodeUTF16(std::u32string_view text) {
    std::string result;

    // The byte order mark tells readers that this is UTF-16
    UnicodeUtils::AppendUTF16(0xFEFF, result);
    for (auto code_point : text) {
        UnicodeUtils::AppendUTF16(code_point, result);
    }

    return result;
}

} // cli
} // vanillapdf
