#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "text/extraction_limits.h"
#include "text/fonts/encoding_tables.h"
#include "text/fonts/encoding_tables_data.h"
#include "text/fonts/font_metrics.h"
#include "text/fonts/font_metrics_data.h"
#include "text/fonts/glyph_list.h"
#include "text/fonts/glyph_list_data.h"

using namespace vanillapdf::cli::text;

// The lookups are binary searches, so an unsorted table would lose entries
TEST(GlyphList, TablesAreSorted) {
    for (std::size_t i = 1; i < ADOBE_GLYPH_LIST_SIZE; i++) {
        EXPECT_LT(std::string_view(ADOBE_GLYPH_LIST[i - 1].name), ADOBE_GLYPH_LIST[i].name);
    }

    for (std::size_t i = 1; i < LATIN_GLYPH_WIDTHS_SIZE; i++) {
        EXPECT_LT(std::string_view(LATIN_GLYPH_WIDTHS[i - 1].name), LATIN_GLYPH_WIDTHS[i].name);
    }
}

TEST(GlyphList, FindsNames) {
    EXPECT_EQ(GlyphList::ToUnicode("A"), U"A");
    EXPECT_EQ(GlyphList::ToUnicode("eacute"), U"\u00E9");
    EXPECT_EQ(GlyphList::ToUnicode("Euro"), U"\u20AC");
    EXPECT_EQ(GlyphList::ToUnicode("zukatakana"), U"\u30BA");
}

TEST(GlyphList, ParsesUnicodeNames) {
    EXPECT_EQ(GlyphList::ToUnicode("uni20AC"), U"\u20AC");
    EXPECT_EQ(GlyphList::ToUnicode("uni00410042"), U"AB");
    EXPECT_EQ(GlyphList::ToUnicode("u1F600"), U"\U0001F600");
    EXPECT_EQ(GlyphList::ToUnicode("uniD800"), U"");
    EXPECT_EQ(GlyphList::ToUnicode("uni20A"), U"");
}

TEST(GlyphList, HandlesSuffixesAndLigatures) {
    EXPECT_EQ(GlyphList::ToUnicode("a.sc"), U"a");
    EXPECT_EQ(GlyphList::ToUnicode("f_f_i"), U"ffi");
    EXPECT_EQ(GlyphList::ToUnicode("f_i.alt"), U"fi");
}

TEST(GlyphList, ReplacesPrivateUseCharacters) {
    EXPECT_EQ(GlyphList::ToUnicode("Asmall"), U"A");
    EXPECT_EQ(GlyphList::ToUnicode("sevenoldstyle"), U"7");
    EXPECT_EQ(GlyphList::ToUnicode("registerserif"), U"\u00AE");
}

TEST(GlyphList, RejectsMeaninglessNames) {
    for (auto name : {".notdef", "", "g12", "cid1234", "glyph7", "C0_1"}) {
        EXPECT_EQ(GlyphList::ToUnicode(name), U"") << name;
    }
}

TEST(GlyphList, KeepsDingbatNamesSeparate) {
    EXPECT_EQ(GlyphList::ToUnicode("a100", GlyphNameSet::ZapfDingbats), U"\u275E");
    EXPECT_EQ(GlyphList::ToUnicode("a100"), U"");
}

TEST(EncodingTables, MapsCodes) {
    EXPECT_EQ(EncodingTables::GetGlyphName(BaseEncoding::Standard, 0x27), "quoteright");
    EXPECT_EQ(EncodingTables::GetGlyphName(BaseEncoding::WinAnsi, 0x27), "quotesingle");
    EXPECT_EQ(EncodingTables::GetGlyphName(BaseEncoding::WinAnsi, 0x80), "Euro");
    EXPECT_EQ(EncodingTables::GetGlyphName(BaseEncoding::WinAnsi, 0xA0), "space");
    EXPECT_EQ(EncodingTables::GetGlyphName(BaseEncoding::MacRoman, 0x8E), "eacute");
    EXPECT_EQ(EncodingTables::GetGlyphName(BaseEncoding::MacRoman, 0xDB), "currency");
    EXPECT_EQ(EncodingTables::GetGlyphName(BaseEncoding::MacExpert, 0x57), "fi");
    EXPECT_EQ(EncodingTables::GetGlyphName(BaseEncoding::Symbol, 0x61), "alpha");
    EXPECT_EQ(EncodingTables::GetGlyphName(BaseEncoding::ZapfDingbats, 0x21), "a1");
    EXPECT_EQ(EncodingTables::GetGlyphName(BaseEncoding::Standard, 0x00), "");
}

// Every glyph an encoding can produce must have a Unicode value
TEST(EncodingTables, EveryNameIsInTheGlyphList) {
    const BaseEncoding encodings[] = {
        BaseEncoding::Standard, BaseEncoding::WinAnsi, BaseEncoding::MacRoman,
        BaseEncoding::MacExpert, BaseEncoding::Symbol, BaseEncoding::ZapfDingbats,
    };

    for (auto encoding : encodings) {
        auto name_set = GlyphNameSet::Standard;
        if (encoding == BaseEncoding::ZapfDingbats) {
            name_set = GlyphNameSet::ZapfDingbats;
        }

        for (int code = 0; code < 256; code++) {
            auto name = EncodingTables::GetGlyphName(encoding, static_cast<std::uint8_t>(code));
            if (!name.empty()) {
                EXPECT_NE(GlyphList::ToUnicode(name, name_set), U"") << name;
            }
        }
    }
}

TEST(FontMetrics, RecognizesStandardFonts) {
    EXPECT_EQ(FontMetrics::FindStandardFont("Helvetica-Oblique"), StandardFont::Helvetica);
    EXPECT_EQ(FontMetrics::FindStandardFont("ABCDEF+Times-BoldItalic"), StandardFont::TimesBoldItalic);
    EXPECT_EQ(FontMetrics::FindStandardFont("Arial,Bold"), StandardFont::HelveticaBold);
    EXPECT_EQ(FontMetrics::FindStandardFont("TimesNewRomanPS-ItalicMT"), StandardFont::TimesItalic);
    EXPECT_EQ(FontMetrics::FindStandardFont("CourierNew"), StandardFont::Courier);
    EXPECT_EQ(FontMetrics::FindStandardFont("ArialNarrow"), std::nullopt);
    EXPECT_EQ(FontMetrics::FindStandardFont("Calibri"), std::nullopt);
}

TEST(FontMetrics, FindsWidths) {
    EXPECT_EQ(FontMetrics::GetGlyphWidth(StandardFont::Courier, "W"), 600);
    EXPECT_EQ(FontMetrics::GetGlyphWidth(StandardFont::Helvetica, "space"), 278);
    EXPECT_EQ(FontMetrics::GetGlyphWidth(StandardFont::HelveticaBold, "A"), 722);
    EXPECT_EQ(FontMetrics::GetGlyphWidth(StandardFont::TimesRoman, "A"), 722);
    EXPECT_EQ(FontMetrics::GetGlyphWidth(StandardFont::Symbol, "alpha"), 631);
    EXPECT_EQ(FontMetrics::GetGlyphWidth(StandardFont::ZapfDingbats, "a1"), 974);
    EXPECT_EQ(FontMetrics::GetGlyphWidth(StandardFont::Helvetica, "g12"), std::nullopt);
}

TEST(GlyphList, CutsOffExcessiveText) {
    std::string ligature;
    std::string code_points = "uni";
    for (std::size_t i = 0; i <= ExtractionLimits::MAXIMUM_CHARACTER_TEXT_LENGTH; i++) {
        ligature += "A_";
        code_points += "0041";
    }

    EXPECT_EQ(GlyphList::ToUnicode(ligature).size(), ExtractionLimits::MAXIMUM_CHARACTER_TEXT_LENGTH);
    EXPECT_EQ(GlyphList::ToUnicode(code_points).size(), ExtractionLimits::MAXIMUM_CHARACTER_TEXT_LENGTH);
}
