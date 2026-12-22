#include "text/fonts/simple_font.h"
#include "text/fonts/font_metrics.h"
#include "utils/object_utils.h"

#include <cstddef>

namespace vanillapdf {
namespace cli {
namespace text {

SimpleFont::SimpleFont(DictionaryObjectHandle* dictionary) : DocumentFontBase(dictionary) {
    auto name = GetName();
    SimpleFontEncoding encoding(dictionary, *name);
    for (std::size_t i = 0; i < m_encoding_text.size(); i++) {
        auto code = static_cast<std::uint8_t>(i);
        m_encoding_text[i] = encoding.GetText(code);
    }

    LoadDefaultWidths(dictionary, encoding);
    LoadWidths(dictionary);
}

void SimpleFont::LoadDefaultWidths(DictionaryObjectHandle* dictionary, const SimpleFontEncoding& encoding) {
    auto name = GetName();
    auto standard_font = FontMetrics::FindStandardFont(*name);
    auto descriptor = ObjectUtils::FindDictionary(dictionary, "FontDescriptor");
    auto missing_width = ObjectUtils::FindNumber(descriptor, "MissingWidth").value_or(FALLBACK_WIDTH);

    for (std::size_t i = 0; i < m_widths.size(); i++) {
        std::optional<double> width;
        if (standard_font.has_value()) {
            auto code = static_cast<std::uint8_t>(i);
            const auto& glyph_name = encoding.GetGlyphName(code);
            width = FontMetrics::GetGlyphWidth(standard_font.value(), glyph_name);
        }

        m_widths[i] = width.value_or(missing_width) * GLYPH_UNIT;
    }
}

void SimpleFont::LoadWidths(DictionaryObjectHandle* dictionary) {
    auto widths = ObjectUtils::FindArray(dictionary, "Widths");
    auto size = ObjectUtils::GetArraySize(widths);
    auto first_code = ObjectUtils::FindNumber(dictionary, "FirstChar").value_or(0);

    for (size_type i = 0; i < size; i++) {
        auto code = first_code + static_cast<double>(i);
        if (code < 0 || code >= static_cast<double>(m_widths.size())) {
            continue;
        }

        auto item = ObjectUtils::GetArrayItem(widths, i);
        auto width = ObjectUtils::ToNumber(item);
        if (width.has_value()) {
            m_widths[static_cast<std::size_t>(code)] = width.value() * GLYPH_UNIT;
        }
    }
}

void SimpleFont::RescaleWidths(double unit) {
    for (auto& width : m_widths) {
        width = width / GLYPH_UNIT * unit;
    }
}

std::vector<FontGlyph> SimpleFont::Decode(std::string_view data) const {
    std::vector<FontGlyph> result;
    result.reserve(data.size());

    for (char character : data) {
        auto code = static_cast<std::uint8_t>(character);
        auto glyph = DecodeCode(code);
        result.push_back(glyph);
    }

    return result;
}

FontGlyph SimpleFont::DecodeCode(std::uint8_t code) const {
    FontGlyph result;
    result.advance = m_widths[code];
    result.is_word_space = code == 0x20;

    auto unicode = FindUnicode(code);
    const auto& encoding_text = m_encoding_text[code];

    if (unicode.has_value()) {
        result.text = unicode.value();
    } else if (!encoding_text.empty()) {
        result.text = encoding_text;
    } else {
        SetUnmapped(result);
    }

    return result;
}

} // text
} // cli
} // vanillapdf
