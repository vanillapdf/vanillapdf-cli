#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "utils/unicode_utils.h"

using namespace std::string_view_literals;
using vanillapdf::cli::UnicodeUtils;

TEST(Unicode, EncodesEveryUTF8Length) {
    EXPECT_EQ(UnicodeUtils::ToUTF8(U"A"), "A");
    EXPECT_EQ(UnicodeUtils::ToUTF8(U"\u00E9"), "\xC3\xA9");
    EXPECT_EQ(UnicodeUtils::ToUTF8(U"\u20AC"), "\xE2\x82\xAC");
    EXPECT_EQ(UnicodeUtils::ToUTF8(U"\U0001F600"), "\xF0\x9F\x98\x80");
}

TEST(Unicode, ReplacesInvalidCodePoints) {
    const std::u32string surrogate(1, static_cast<char32_t>(0xD800));
    const std::u32string too_large(1, static_cast<char32_t>(0x110000));

    EXPECT_EQ(UnicodeUtils::ToUTF8(surrogate), "\xEF\xBF\xBD");
    EXPECT_EQ(UnicodeUtils::ToUTF8(too_large), "\xEF\xBF\xBD");
}

TEST(Unicode, DecodesUTF16) {
    EXPECT_EQ(UnicodeUtils::DecodeUTF16("\x00\x41\x20\xAC"sv), U"A\u20AC");
    EXPECT_EQ(UnicodeUtils::DecodeUTF16("\xD8\x3D\xDE\x00"sv), U"\U0001F600");
}

TEST(Unicode, DecodesMalformedUtf16) {
    // A lone high surrogate, a lone low surrogate and an odd trailing byte
    EXPECT_EQ(UnicodeUtils::DecodeUTF16("\xD8\x3D"sv), U"\uFFFD");
    EXPECT_EQ(UnicodeUtils::DecodeUTF16("\xDE\x00"sv), U"\uFFFD");
    EXPECT_EQ(UnicodeUtils::DecodeUTF16("\x00\x41\x00"sv), U"A");
}

TEST(Unicode, SanitizesUtf8) {
    EXPECT_EQ(UnicodeUtils::SanitizeUTF8("caf\xC3\xA9 \xF0\x9F\x98\x80"), "caf\xC3\xA9 \xF0\x9F\x98\x80");
    EXPECT_EQ(UnicodeUtils::SanitizeUTF8("caf\xE9!"), "caf\xEF\xBF\xBD!");

    // Truncated, overlong and a surrogate
    EXPECT_EQ(UnicodeUtils::SanitizeUTF8("\xE2\x82"), "\xEF\xBF\xBD\xEF\xBF\xBD");
    EXPECT_EQ(UnicodeUtils::SanitizeUTF8("\xC0\x80"), "\xEF\xBF\xBD\xEF\xBF\xBD");
    EXPECT_EQ(UnicodeUtils::SanitizeUTF8("\xED\xA0\x80"), "\xEF\xBF\xBD\xEF\xBF\xBD\xEF\xBF\xBD");
}

TEST(Unicode, ExpandsLigatures) {
    EXPECT_EQ(UnicodeUtils::ExpandLigatures(U"o\uFB03ce \uFB01le"), U"office file");
}

TEST(Unicode, EscapesControlCharacters) {
    EXPECT_EQ(UnicodeUtils::EscapeControlCharacters("Jos\xC3\xA9 \xE6\x97\xA5"), "Jos\xC3\xA9 \xE6\x97\xA5");
    EXPECT_EQ(UnicodeUtils::EscapeControlCharacters("\x1B[2J"), "\\x1B[2J");
    EXPECT_EQ(UnicodeUtils::EscapeControlCharacters("a\n\x7F"), "a\\x0A\\x7F");

    // U+009B starts an escape sequence as well, and so does its byte on some terminals
    EXPECT_EQ(UnicodeUtils::EscapeControlCharacters("\xC2\x9B"), "\\xC2\\x9B");
    EXPECT_EQ(UnicodeUtils::EscapeControlCharacters("\x9B"), "\\x9B");
    EXPECT_EQ(UnicodeUtils::EscapeControlCharacters("\xC2\xA0"), "\xC2\xA0");
}
