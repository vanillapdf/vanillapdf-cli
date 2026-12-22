#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "text/fonts/byte_reader.h"
#include "text/fonts/cff_charset.h"
#include "text/fonts/cff_dictionary_reader.h"
#include "text/fonts/cff_index.h"
#include "text/fonts/cff_top_dictionary.h"

using namespace std::string_view_literals;
using namespace vanillapdf::cli::text;

TEST(ByteReader, ReadsBigEndianNumbers) {
    ByteReader reader("\x01\x02\x03\xFF\xFF\xFF\xFF"sv, 0);
    EXPECT_EQ(reader.Read(1), 1u);
    EXPECT_EQ(reader.Read(2), 0x0203u);
    EXPECT_EQ(reader.Read(4), 0xFFFFFFFFu);
    EXPECT_FALSE(reader.HasFailed());
}

TEST(ByteReader, FailsAtTheEnd) {
    ByteReader reader("\x01"sv, 0);
    EXPECT_EQ(reader.Read(2), 0u);
    EXPECT_TRUE(reader.HasFailed());

    ByteReader outside("\x01"sv, static_cast<std::size_t>(-1));
    EXPECT_EQ(outside.Read(1), 0u);
    EXPECT_TRUE(outside.HasFailed());
}

TEST(ByteReader, RejectsNumbersThatDoNotFit) {
    ByteReader reader("\x01\x02\x03\x04\x05"sv, 0);
    EXPECT_EQ(reader.Read(5), 0u);
    EXPECT_TRUE(reader.HasFailed());
}

static std::optional<std::size_t> read_operand(std::string_view operand) {
    auto data = std::string(operand) + "\x0F";
    CFFDictionaryReader reader(data);
    if (!reader.ReadNext() || reader.GetOperator() != 15) {
        return std::nullopt;
    }

    return reader.GetOperand();
}

TEST(CFFDictionaryReader, ReadsEveryIntegerFormat) {
    EXPECT_EQ(read_operand("\x8B"sv), 0u);
    EXPECT_EQ(read_operand("\xF6"sv), 107u);
    EXPECT_EQ(read_operand("\xF7\x00"sv), 108u);
    EXPECT_EQ(read_operand("\xFA\xFF"sv), 1131u);
    EXPECT_EQ(read_operand("\x1C\x27\x10"sv), 10000u);
    EXPECT_EQ(read_operand("\x1D\x00\x01\x86\xA0"sv), 100000u);
}

TEST(CFFDictionaryReader, ReadsOtherNumbersAsZero) {
    // -1, -108 and the real number 0.5
    EXPECT_EQ(read_operand("\x8A"sv), 0u);
    EXPECT_EQ(read_operand("\xFB\x00"sv), 0u);
    EXPECT_EQ(read_operand("\x1E\x0A\x5F"sv), 0u);
}

TEST(CFFDictionaryReader, KeepsTheLastOperand) {
    EXPECT_EQ(read_operand("\x8C\x8D"sv), 2u);

    // Reserved bytes do not count
    EXPECT_EQ(read_operand("\x8C\x16\x1F\xFF"sv), 1u);
}

TEST(CFFDictionaryReader, EndsWithoutAnOperator) {
    for (auto data : {""sv, "\x8C"sv, "\x1D\x00"sv, "\x1E\x12"sv}) {
        CFFDictionaryReader reader(data);
        EXPECT_FALSE(reader.ReadNext());
    }
}

TEST(CFFTopDictionary, ReadsOffsets) {
    CFFTopDictionary dictionary("\x8C\x0F\x8D\x10\x8E\x11"sv);
    EXPECT_EQ(dictionary.GetCharsetOffset(), 1u);
    EXPECT_EQ(dictionary.GetEncodingOffset(), 2u);
    EXPECT_EQ(dictionary.GetCharstringsOffset(), 3u);
    EXPECT_FALSE(dictionary.IsCIDFont());
}

TEST(CFFTopDictionary, RecognizesCIDFonts) {
    EXPECT_TRUE(CFFTopDictionary("\x8B\x8B\x8B\x0C\x1E"sv).IsCIDFont());

    // The same number without the escape is not an operator
    EXPECT_FALSE(CFFTopDictionary("\x1E\x0F"sv).IsCIDFont());
}

TEST(CFFIndex, ReadsItems) {
    std::size_t position = 1;
    auto index = CFFIndex::Read("x\x00\x02\x01\x01\x03\x04" "abcd"sv, position);
    ASSERT_TRUE(index.has_value());
    ASSERT_EQ(index->GetSize(), 2u);
    EXPECT_EQ(index->GetItem(0), "ab");
    EXPECT_EQ(index->GetItem(1), "c");
    EXPECT_EQ(index->GetItem(2), "");
    EXPECT_EQ(position, 10u);
}

TEST(CFFIndex, ReadsAnEmptyIndex) {
    std::size_t position = 0;
    auto index = CFFIndex::Read("\x00\x00z"sv, position);
    ASSERT_TRUE(index.has_value());
    EXPECT_EQ(index->GetSize(), 0u);
    EXPECT_EQ(position, 2u);
}

TEST(CFFIndex, RejectsInvalidOffsets) {
    for (auto data : {
        // Offset sizes of 0 and 5
        "\x00\x01\x00\x01\x02" "a"sv, "\x00\x01\x05\x00\x00\x00\x00\x01\x00\x00\x00\x00\x02" "a"sv,
        // An offset of 0, a negative size, and an end out of bounds
        "\x00\x01\x01\x00\x01" "a"sv, "\x00\x01\x01\x02\x01" "a"sv, "\x00\x01\x01\x01\x03" "a"sv,
        "\x00\x01\x04\x00\x00\x00\x01\xFF\xFF\xFF\xFF" "a"sv,
        // Cut off
        ""sv, "\x00"sv, "\xFF\xFF\x01"sv,
    }) {
        std::size_t position = 0;
        EXPECT_FALSE(CFFIndex::Read(data, position).has_value()) << data.size();
        EXPECT_EQ(position, 0u);
    }
}

TEST(CFFCharset, KnowsIsoAdobe) {
    CFFCharset charset("", 0, 1000);
    EXPECT_EQ(charset.GetStringNumber(0), 0u);
    EXPECT_EQ(charset.GetStringNumber(228), 228u);
    EXPECT_EQ(charset.GetStringNumber(229), std::nullopt);
}

TEST(CFFCharset, ReadsListsAndRanges) {
    CFFCharset list("...\x00\x00\x07\x00\x05"sv, 3, 3);
    EXPECT_EQ(list.GetStringNumber(1), 7u);
    EXPECT_EQ(list.GetStringNumber(2), 5u);

    CFFCharset ranges("...\x01\x00\x07\x01\x00\x20\x00"sv, 3, 4);
    EXPECT_EQ(ranges.GetStringNumber(2), 8u);
    EXPECT_EQ(ranges.GetStringNumber(3), 0x20u);
}

// The size of a range must not make the charset larger than the font
TEST(CFFCharset, LimitsTheGlyphCount) {
    CFFCharset charset("...\x02\x00\x07\xFF\xFF"sv, 3, 5);
    EXPECT_EQ(charset.GetStringNumber(4), 10u);
    EXPECT_EQ(charset.GetStringNumber(5), std::nullopt);
}

TEST(CFFCharset, SurvivesMalformedData) {
    CFFCharset unknown_format("...\x07\x00\x07"sv, 3, 5);
    EXPECT_EQ(unknown_format.GetStringNumber(1), std::nullopt);

    CFFCharset outside("", 100, 5);
    EXPECT_EQ(outside.GetStringNumber(0), 0u);
}
