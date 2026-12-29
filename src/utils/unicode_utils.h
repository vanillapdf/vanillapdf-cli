#ifndef _VANILLAPDF_CLI_UNICODE_UTILS_H
#define _VANILLAPDF_CLI_UNICODE_UTILS_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {

class UnicodeUtils {
public:
    /**
     * @brief Stands for text that could not be decoded.
     */
    static constexpr char32_t REPLACEMENT_CHARACTER = 0xFFFD;

    static bool IsPrivateUse(char32_t code_point);

    /**
     * @brief Whether the value is a code point other than a surrogate.
     */
    static bool IsScalarValue(char32_t code_point);

    /**
     * @brief Reads one UTF-16BE code point at \p position and advances \p position past it.
     *
     * At least two bytes must be available. Unpaired surrogates give U+FFFD.
     */
    static char32_t ReadUTF16CodePoint(std::string_view data, std::size_t& position);

    /**
     * @brief Decodes UTF-16BE without a byte order mark. An odd trailing byte is ignored.
     */
    static std::u32string DecodeUTF16(std::string_view data);

    /**
     * @brief Appends a code point encoded as UTF-16BE. Invalid values are written as U+FFFD.
     */
    static void AppendUTF16(char32_t code_point, std::string& output);

    /**
     * @brief Decodes UTF-8, or returns no value when any part of it is invalid.
     */
    static std::optional<std::u32string> DecodeUTF8(std::string_view text);

    /**
     * @brief Appends a code point encoded as UTF-8. Invalid values are written as U+FFFD.
     */
    static void AppendUTF8(char32_t code_point, std::string& output);

    static std::string ToUTF8(std::u32string_view text);

    /**
     * @brief Replaces every byte that is not part of valid UTF-8 with U+FFFD.
     */
    static std::string SanitizeUTF8(std::string_view text);

    /**
     * @brief Writes control characters and invalid bytes as \\x and two digits, so that the
     * text cannot control the terminal it is printed to.
     */
    static std::string EscapeControlCharacters(std::string_view text);

    /**
     * @brief Replaces the Latin ligatures U+FB00 to U+FB06 with their letters.
     */
    static std::u32string ExpandLigatures(std::u32string_view text);

private:
    static constexpr char32_t FIRST_LIGATURE = 0xFB00;
    static constexpr char32_t LAST_LIGATURE = 0xFB06;

    static constexpr const char32_t* LIGATURE_LETTERS[] = {
        U"ff", U"fi", U"fl", U"ffi", U"ffl", U"st", U"st",
    };

    static std::uint16_t ReadUTF16Unit(std::string_view data, std::size_t position);
    static void AppendUTF16Unit(char32_t unit, std::string& output);

    // Whether a UTF-8 sequence is a control character: U+0000 to U+001F or U+007F to U+009F
    static bool IsControlSequence(std::string_view sequence);

    // The length of the UTF-8 sequence at the start of the text, or 0 if it is invalid
    static std::size_t GetUTF8SequenceLength(std::string_view text);

    // Read the UTF-8 sequence at the start of the text. Returns its length, or 0 if it is invalid.
    static std::size_t ReadUTF8Sequence(std::string_view text, char32_t& code_point);
};

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_UNICODE_UTILS_H */
