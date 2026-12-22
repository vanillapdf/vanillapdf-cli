#include "text/fonts/font_metrics.h"
#include "text/fonts/font_metrics_data.h"

#include <algorithm>

namespace vanillapdf {
namespace cli {
namespace text {

std::string_view FontMetrics::StripSubsetTag(std::string_view font_name) {
    if (font_name.size() <= SUBSET_TAG_LENGTH || font_name[SUBSET_TAG_LENGTH] != '+') {
        return font_name;
    }

    auto tag = font_name.substr(0, SUBSET_TAG_LENGTH);
    bool is_tag = std::all_of(tag.begin(), tag.end(), [](char letter) {
        return letter >= 'A' && letter <= 'Z';
    });

    if (!is_tag) {
        return font_name;
    }

    return font_name.substr(SUBSET_TAG_LENGTH + 1);
}

std::optional<StandardFont> FontMetrics::FindStandardFont(std::string_view font_name) {
    auto name = StripSubsetTag(font_name);
    bool is_bold = Contains(name, "Bold");
    bool is_italic = Contains(name, "Italic") || Contains(name, "Oblique");

    // The narrow variants have different widths
    if (Contains(name, "Narrow") || Contains(name, "Condensed")) {
        return std::nullopt;
    }

    if (name == "Symbol" || StartsWith(name, "Symbol,") || name == "SymbolMT") {
        return StandardFont::Symbol;
    }

    if (name == "ZapfDingbats") {
        return StandardFont::ZapfDingbats;
    }

    if (StartsWith(name, "Courier")) {
        return StandardFont::Courier;
    }

    if (StartsWith(name, "Helvetica") || StartsWith(name, "Arial")) {
        return is_bold ? StandardFont::HelveticaBold : StandardFont::Helvetica;
    }

    if (StartsWith(name, "Times")) {
        return SelectTimesVariant(is_bold, is_italic);
    }

    return std::nullopt;
}

std::optional<double> FontMetrics::GetGlyphWidth(StandardFont font, std::string_view glyph_name) {
    if (font == StandardFont::Symbol || font == StandardFont::ZapfDingbats) {
        const auto* entry = font == StandardFont::Symbol
            ? FindEntry(SYMBOL_GLYPH_WIDTHS, SYMBOL_GLYPH_WIDTHS_SIZE, glyph_name)
            : FindEntry(ZAPF_DINGBATS_GLYPH_WIDTHS, ZAPF_DINGBATS_GLYPH_WIDTHS_SIZE, glyph_name);

        if (entry == nullptr) {
            return std::nullopt;
        }

        return entry->width;
    }

    const auto* entry = FindEntry(LATIN_GLYPH_WIDTHS, LATIN_GLYPH_WIDTHS_SIZE, glyph_name);
    if (entry == nullptr) {
        return std::nullopt;
    }

    auto column = static_cast<std::size_t>(font);
    return entry->widths[column];
}

StandardFont FontMetrics::SelectTimesVariant(bool is_bold, bool is_italic) {
    if (is_bold && is_italic) {
        return StandardFont::TimesBoldItalic;
    }

    if (is_bold) {
        return StandardFont::TimesBold;
    }

    return is_italic ? StandardFont::TimesItalic : StandardFont::TimesRoman;
}

bool FontMetrics::Contains(std::string_view text, std::string_view value) {
    return text.find(value) != std::string_view::npos;
}

bool FontMetrics::StartsWith(std::string_view text, std::string_view prefix) {
    return text.substr(0, prefix.size()) == prefix;
}

template<typename Entry>
const Entry* FontMetrics::FindEntry(const Entry* table, std::size_t size, std::string_view name) {
    const Entry* end = table + size;
    const Entry* entry = std::lower_bound(table, end, name,
        [](const Entry& candidate, std::string_view value) {
            return std::string_view(candidate.name) < value;
        });

    if (entry == end || name != entry->name) {
        return nullptr;
    }

    return entry;
}

} // text
} // cli
} // vanillapdf
