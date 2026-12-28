#include "utils/encoding.h"
#include "utils/error.h"
#include "utils/handle_guard.h"
#include "utils/unicode_utils.h"

#include <cstdint>
#include <stdexcept>
#include <string_view>

namespace vanillapdf {
namespace cli {

std::string to_string_utf8(StringObjectHandle* string_object) {
    BufferGuard buffer;
    THROW_IF_NOT_SUCCESS(StringObject_GetValue(string_object, buffer.out()), "Failed to get string value");

    string_type raw_data = nullptr;
    size_type raw_size = 0;
    THROW_IF_NOT_SUCCESS(Buffer_GetData(buffer, &raw_data, &raw_size), "Failed to read string data");

    // Buffer_GetData gives a null pointer for an empty string, which TextStringEncoding_Detect rejects
    // See also: https://github.com/vanillapdf/vanillapdf/issues/814
    if (raw_size == 0) {
        return std::string();
    }

    TextStringEncodingType encoding = TextStringEncodingType_Undefined;
    THROW_IF_NOT_SUCCESS(TextStringEncoding_Detect(raw_data, raw_size, &encoding), "Failed to detect string encoding");

    std::string_view data(raw_data, raw_size);
    std::string result;

    switch (encoding) {
        case TextStringEncodingType_PDFDocEncoding: {
            result.reserve(data.size());
            for (size_t i = 0; i < data.size(); i++) {
                auto encoded_byte = static_cast<uint8_t>(data[i]);
                uint32_t code_point = 0;
                THROW_IF_NOT_SUCCESS(TextStringEncoding_PDFDocEncodingByteToUnicode(encoded_byte, &code_point),
                    "Failed to decode PDFDocEncoding character");

                auto code_point_converted = static_cast<char32_t>(code_point);
                UnicodeUtils::AppendUTF8(code_point_converted, result);
            }

            break;
        }
        case TextStringEncodingType_UTF16BE: {
            // Skip the 2-byte BOM
            auto payload = data.substr(2);
            result.reserve(payload.size());

            size_t position = 0;
            while (position + 1 < payload.size()) {
                auto code_point = UnicodeUtils::ReadUTF16CodePoint(payload, position);
                UnicodeUtils::AppendUTF8(code_point, result);
            }

            break;
        }
        case TextStringEncodingType_UTF8: {
            // Strip the 3-byte BOM
            auto payload = data.substr(3);
            result = std::string(payload);
            break;
        }
        default:
            throw std::logic_error("Unhandled TextStringEncodingType value");
    }

    return result;
}

} // cli
} // vanillapdf
