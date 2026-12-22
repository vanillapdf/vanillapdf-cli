#ifndef _VANILLAPDF_CLI_UNICODE_H
#define _VANILLAPDF_CLI_UNICODE_H

#include <cstddef>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {

// Stands for text that could not be decoded
constexpr char32_t REPLACEMENT_CHARACTER = 0xFFFD;

// Read one UTF-16BE code point starting at position and advance position past it.
// At least two bytes must be available. Unpaired surrogates give U+FFFD.
char32_t read_utf16be_code_point(std::string_view data, std::size_t& position);

// Decode UTF-16BE bytes without a byte order mark. An odd trailing byte is ignored.
std::u32string decode_utf16be(std::string_view data);

// Append a code point encoded as UTF-8. Surrogates and values above U+10FFFF
// are written as U+FFFD.
void append_utf8(char32_t code_point, std::string& output);

std::string to_utf8(std::u32string_view text);

// Replace every byte that is not part of valid UTF-8 with U+FFFD
std::string sanitize_utf8(std::string_view text);

// Replace the Latin ligatures U+FB00 to U+FB06 with their letters
std::u32string expand_ligatures(std::u32string_view text);

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_UNICODE_H */
