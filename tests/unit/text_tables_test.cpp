#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "text/encoding_tables.h"
#include "text/encoding_tables_data.h"
#include "text/font_metrics.h"
#include "text/font_metrics_data.h"
#include "text/glyph_list.h"
#include "text/glyph_list_data.h"

using namespace vanillapdf::cli;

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
    EXPECT_EQ(glyph_name_to_unicode("A"), U"A");
    EXPECT_EQ(glyph_name_to_unicode("eacute"), U"\u00E9");
    EXPECT_EQ(glyph_name_to_unicode("Euro"), U"\u20AC");
    EXPECT_EQ(glyph_name_to_unicode("zukatakana"), U"\u30BA");
}

TEST(GlyphList, ParsesUnicodeNames) {
    EXPECT_EQ(glyph_name_to_unicode("uni20AC"), U"\u20AC");
    EXPECT_EQ(glyph_name_to_unicode("uni00410042"), U"AB");
    EXPECT_EQ(glyph_name_to_unicode("u1F600"), U"\U0001F600");
    EXPECT_EQ(glyph_name_to_unicode("uniD800"), U"");
    EXPECT_EQ(glyph_name_to_unicode("uni20A"), U"");
}

TEST(GlyphList, HandlesSuffixesAndLigatures) {
    EXPECT_EQ(glyph_name_to_unicode("a.sc"), U"a");
    EXPECT_EQ(glyph_name_to_unicode("f_f_i"), U"ffi");
    EXPECT_EQ(glyph_name_to_unicode("f_i.alt"), U"fi");
}

TEST(GlyphList, ReplacesPrivateUseCharacters) {
    EXPECT_EQ(glyph_name_to_unicode("Asmall"), U"A");
    EXPECT_EQ(glyph_name_to_unicode("sevenoldstyle"), U"7");
    EXPECT_EQ(glyph_name_to_unicode("registerserif"), U"\u00AE");
}

TEST(GlyphList, RejectsMeaninglessNames) {
    for (auto name : {".notdef", "", "g12", "cid1234", "glyph7", "C0_1"}) {
        EXPECT_EQ(glyph_name_to_unicode(name), U"") << name;
    }
}

TEST(GlyphList, KeepsDingbatNamesSeparate) {
    EXPECT_EQ(glyph_name_to_unicode("a100", GlyphNameSet::ZapfDingbats), U"\u275E");
    EXPECT_EQ(glyph_name_to_unicode("a100"), U"");
}

TEST(EncodingTables, MapsCodes) {
    EXPECT_EQ(encoding_glyph_name(BaseEncoding::Standard, 0x27), "quoteright");
    EXPECT_EQ(encoding_glyph_name(BaseEncoding::WinAnsi, 0x27), "quotesingle");
    EXPECT_EQ(encoding_glyph_name(BaseEncoding::WinAnsi, 0x80), "Euro");
    EXPECT_EQ(encoding_glyph_name(BaseEncoding::WinAnsi, 0xA0), "space");
    EXPECT_EQ(encoding_glyph_name(BaseEncoding::MacRoman, 0x8E), "eacute");
    EXPECT_EQ(encoding_glyph_name(BaseEncoding::MacRoman, 0xDB), "currency");
    EXPECT_EQ(encoding_glyph_name(BaseEncoding::MacExpert, 0x57), "fi");
    EXPECT_EQ(encoding_glyph_name(BaseEncoding::Symbol, 0x61), "alpha");
    EXPECT_EQ(encoding_glyph_name(BaseEncoding::ZapfDingbats, 0x21), "a1");
    EXPECT_EQ(encoding_glyph_name(BaseEncoding::Standard, 0x00), "");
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
            auto name = encoding_glyph_name(encoding, static_cast<std::uint8_t>(code));
            if (!name.empty()) {
                EXPECT_NE(glyph_name_to_unicode(name, name_set), U"") << name;
            }
        }
    }
}

TEST(FontMetrics, RecognizesStandardFonts) {
    EXPECT_EQ(find_standard_font("Helvetica-Oblique"), StandardFont::Helvetica);
    EXPECT_EQ(find_standard_font("ABCDEF+Times-BoldItalic"), StandardFont::TimesBoldItalic);
    EXPECT_EQ(find_standard_font("Arial,Bold"), StandardFont::HelveticaBold);
    EXPECT_EQ(find_standard_font("TimesNewRomanPS-ItalicMT"), StandardFont::TimesItalic);
    EXPECT_EQ(find_standard_font("CourierNew"), StandardFont::Courier);
    EXPECT_EQ(find_standard_font("ArialNarrow"), std::nullopt);
    EXPECT_EQ(find_standard_font("Calibri"), std::nullopt);
}

TEST(FontMetrics, FindsWidths) {
    EXPECT_EQ(standard_glyph_width(StandardFont::Courier, "W"), 600);
    EXPECT_EQ(standard_glyph_width(StandardFont::Helvetica, "space"), 278);
    EXPECT_EQ(standard_glyph_width(StandardFont::HelveticaBold, "A"), 722);
    EXPECT_EQ(standard_glyph_width(StandardFont::TimesRoman, "A"), 722);
    EXPECT_EQ(standard_glyph_width(StandardFont::Symbol, "alpha"), 631);
    EXPECT_EQ(standard_glyph_width(StandardFont::ZapfDingbats, "a1"), 974);
    EXPECT_EQ(standard_glyph_width(StandardFont::Helvetica, "g12"), std::nullopt);
}
