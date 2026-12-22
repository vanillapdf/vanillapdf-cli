#include "text/font_metrics.h"
#include "text/font_metrics_data.h"

#include <algorithm>
#include <cstddef>

namespace vanillapdf {
namespace cli {

namespace {

const std::size_t SUBSET_TAG_LENGTH = 6;

bool contains(std::string_view text, std::string_view value) {
    return text.find(value) != std::string_view::npos;
}

bool starts_with(std::string_view text, std::string_view prefix) {
    return text.substr(0, prefix.size()) == prefix;
}

// Binary search in a table sorted by glyph name
template<typename Entry>
const Entry* find_entry(const Entry* table, std::size_t size, std::string_view name) {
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

std::optional<double> to_width(const GlyphWidth* entry) {
    if (entry == nullptr) {
        return std::nullopt;
    }

    return entry->width;
}

} // namespace

std::string_view strip_subset_tag(std::string_view font_name) {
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

std::optional<StandardFont> find_standard_font(std::string_view font_name) {
    auto name = strip_subset_tag(font_name);
    bool is_bold = contains(name, "Bold");
    bool is_italic = contains(name, "Italic") || contains(name, "Oblique");

    // The narrow variants have different widths
    if (contains(name, "Narrow") || contains(name, "Condensed")) {
        return std::nullopt;
    }

    if (name == "Symbol" || starts_with(name, "Symbol,") || name == "SymbolMT") {
        return StandardFont::Symbol;
    }

    if (name == "ZapfDingbats") {
        return StandardFont::ZapfDingbats;
    }

    if (starts_with(name, "Courier")) {
        return StandardFont::Courier;
    }

    if (starts_with(name, "Helvetica") || starts_with(name, "Arial")) {
        return is_bold ? StandardFont::HelveticaBold : StandardFont::Helvetica;
    }

    if (starts_with(name, "Times")) {
        if (is_bold && is_italic) {
            return StandardFont::TimesBoldItalic;
        }

        if (is_bold) {
            return StandardFont::TimesBold;
        }

        return is_italic ? StandardFont::TimesItalic : StandardFont::TimesRoman;
    }

    return std::nullopt;
}

std::optional<double> standard_glyph_width(StandardFont font, std::string_view glyph_name) {
    if (font == StandardFont::Symbol) {
        const auto* entry = find_entry(SYMBOL_GLYPH_WIDTHS, SYMBOL_GLYPH_WIDTHS_SIZE, glyph_name);
        return to_width(entry);
    }

    if (font == StandardFont::ZapfDingbats) {
        const auto* entry = find_entry(ZAPF_DINGBATS_GLYPH_WIDTHS, ZAPF_DINGBATS_GLYPH_WIDTHS_SIZE, glyph_name);
        return to_width(entry);
    }

    const auto* entry = find_entry(LATIN_GLYPH_WIDTHS, LATIN_GLYPH_WIDTHS_SIZE, glyph_name);
    if (entry == nullptr) {
        return std::nullopt;
    }

    auto column = static_cast<std::size_t>(font);
    return entry->widths[column];
}

} // cli
} // vanillapdf
