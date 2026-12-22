#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "text/fonts/cff_font_program.h"
#include "text/fonts/type1_font_program.h"

using namespace vanillapdf::cli::text;

static std::string byte(std::size_t value) {
    return std::string(1, static_cast<char>(value));
}

static std::string two_bytes(std::size_t value) {
    return byte(value >> 8) + byte(value & 0xFF);
}

static std::string make_index(const std::vector<std::string>& items) {
    auto result = two_bytes(items.size());
    if (items.empty()) {
        return result;
    }

    result += byte(1);
    std::size_t offset = 1;
    result += byte(offset);
    for (const auto& item : items) {
        offset += item.size();
        result += byte(offset);
    }

    for (const auto& item : items) {
        result += item;
    }

    return result;
}

// Operand and operator of a top dictionary, always of the same size
static std::string make_entry(std::size_t value, std::size_t operator_code) {
    return byte(28) + two_bytes(value) + byte(operator_code);
}

// A font with the glyphs .notdef, fi, A and custom
static std::string make_font(const std::string& encoding) {
    const auto charset = byte(0) + two_bytes(109) + two_bytes(34) + two_bytes(391);
    const auto charstrings = make_index({"x", "x", "x", "x"});

    auto make = [&](std::size_t charset_offset) {
        auto encoding_offset = charset_offset + charset.size();
        auto charstrings_offset = encoding_offset + encoding.size();
        auto top = make_entry(charset_offset, 15) + make_entry(encoding_offset, 16)
            + make_entry(charstrings_offset, 17);
        return byte(1) + byte(0) + byte(4) + byte(1) + make_index({"Test"}) + make_index({top})
            + make_index({"custom"}) + make_index({});
    };

    auto size = make(0).size();
    return make(size) + charset + encoding + charstrings;
}

static std::optional<GlyphNames> read_type1_encoding(std::string_view data) {
    Type1FontProgram program(data);
    return program.ReadEncoding();
}

static std::optional<GlyphNames> read_cff_encoding(std::string_view data) {
    CFFFontProgram program(data);
    return program.ReadEncoding();
}

TEST(Type1Encoding, ReadsEntries) {
    auto names = read_type1_encoding(
        "%!PS-AdobeFont-1.0: CMR10\n/Encoding 256 array\n0 1 255 {1 index exch /.notdef put} for\n"
        "dup 12 /fi put\ndup 8#101/A put\ndup 300 /B put\nreadonly def\ndup 13 /fl put\n");

    ASSERT_TRUE(names.has_value());
    EXPECT_EQ((*names)[12], "fi");
    EXPECT_EQ((*names)[65], "A");
    EXPECT_EQ((*names)[13], "");
}

TEST(Type1Encoding, KnowsStandardEncoding) {
    auto names = read_type1_encoding("/Encoding StandardEncoding def");
    ASSERT_TRUE(names.has_value());
    EXPECT_EQ((*names)[0xAE], "fi");
}

TEST(Type1Encoding, RejectsOtherData) {
    EXPECT_FALSE(read_type1_encoding("").has_value());
    EXPECT_FALSE(read_type1_encoding("/Encoding").has_value());
    EXPECT_FALSE(read_type1_encoding("/Encoding 256 array dup").has_value());
}

TEST(CFFEncoding, ReadsCodeList) {
    auto names = read_cff_encoding(make_font(byte(0) + byte(3) + byte(12) + byte(65) + byte(200)));
    ASSERT_TRUE(names.has_value());
    EXPECT_EQ((*names)[12], "fi");
    EXPECT_EQ((*names)[65], "A");
    EXPECT_EQ((*names)[200], "custom");
    EXPECT_EQ((*names)[13], "");
}

TEST(CFFEncoding, ReadsRangesAndSupplements) {
    // One range of three codes, then code 90 for string 34, which is A
    auto names = read_cff_encoding(make_font(
        byte(0x81) + byte(1) + byte(10) + byte(2) + byte(1) + byte(90) + two_bytes(34)));
    ASSERT_TRUE(names.has_value());
    EXPECT_EQ((*names)[10], "fi");
    EXPECT_EQ((*names)[11], "A");
    EXPECT_EQ((*names)[12], "custom");
    EXPECT_EQ((*names)[90], "A");
}

// Every truncation has to be noticed without reading out of bounds
TEST(CFFEncoding, SurvivesTruncation) {
    auto font = make_font(byte(0) + byte(3) + byte(12) + byte(65) + byte(200));
    for (std::size_t size = 0; size < font.size(); size++) {
        read_cff_encoding(std::string_view(font).substr(0, size));
    }

    EXPECT_FALSE(read_cff_encoding("").has_value());
    EXPECT_FALSE(read_cff_encoding("OTTO").has_value());
}
