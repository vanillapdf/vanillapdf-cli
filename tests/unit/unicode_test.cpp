#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "utils/unicode.h"

using namespace std::string_view_literals;
using vanillapdf::cli::decode_utf16be;
using vanillapdf::cli::expand_ligatures;
using vanillapdf::cli::to_utf8;

TEST(Unicode, EncodesEveryUtf8Length) {
    EXPECT_EQ(to_utf8(U"A"), "A");
    EXPECT_EQ(to_utf8(U"\u00E9"), "\xC3\xA9");
    EXPECT_EQ(to_utf8(U"\u20AC"), "\xE2\x82\xAC");
    EXPECT_EQ(to_utf8(U"\U0001F600"), "\xF0\x9F\x98\x80");
}

TEST(Unicode, ReplacesInvalidCodePoints) {
    const std::u32string surrogate(1, static_cast<char32_t>(0xD800));
    const std::u32string too_large(1, static_cast<char32_t>(0x110000));

    EXPECT_EQ(to_utf8(surrogate), "\xEF\xBF\xBD");
    EXPECT_EQ(to_utf8(too_large), "\xEF\xBF\xBD");
}

TEST(Unicode, DecodesUtf16) {
    EXPECT_EQ(decode_utf16be("\x00\x41\x20\xAC"sv), U"A\u20AC");
    EXPECT_EQ(decode_utf16be("\xD8\x3D\xDE\x00"sv), U"\U0001F600");
}

TEST(Unicode, DecodesMalformedUtf16) {
    // A lone high surrogate, a lone low surrogate and an odd trailing byte
    EXPECT_EQ(decode_utf16be("\xD8\x3D"sv), U"\uFFFD");
    EXPECT_EQ(decode_utf16be("\xDE\x00"sv), U"\uFFFD");
    EXPECT_EQ(decode_utf16be("\x00\x41\x00"sv), U"A");
}

TEST(Unicode, ExpandsLigatures) {
    EXPECT_EQ(expand_ligatures(U"o\uFB03ce \uFB01le"), U"office file");
}
