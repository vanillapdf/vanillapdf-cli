#include "text/fonts/composite_font.h"
#include "text/fonts/cmap_parser.h"
#include "text/fonts/predefined_cmaps.h"
#include "utils/object_utils.h"

#include <cstddef>

namespace vanillapdf {
namespace cli {
namespace text {

CompositeFont::CompositeFont(DictionaryObjectHandle* dictionary)
    : DocumentFontBase(dictionary),
    m_encoding(LoadEncoding(dictionary)),
    m_metrics(LoadMetrics(dictionary, m_encoding.IsVertical())) {
}

CMap CompositeFont::LoadEncoding(DictionaryObjectHandle* dictionary) {
    auto encoding = ObjectUtils::FindObject(dictionary, "Encoding");
    auto data = ObjectUtils::ToStreamData(encoding);
    if (data.has_value()) {
        return CMapParser::Parse(data.value());
    }

    auto name = ObjectUtils::ToName(encoding).value_or("Identity-H");
    return PredefinedCMaps::Create(name);
}

CompositeFontMetrics CompositeFont::LoadMetrics(DictionaryObjectHandle* dictionary, bool is_vertical) {
    auto descendants = ObjectUtils::FindArray(dictionary, "DescendantFonts");
    auto descendant_object = ObjectUtils::GetArrayItem(descendants, 0);
    auto descendant = ObjectUtils::ToDictionary(descendant_object);
    return CompositeFontMetrics(descendant, is_vertical);
}

std::vector<FontGlyph> CompositeFont::Decode(std::string_view data) const {
    std::vector<FontGlyph> result;
    std::size_t position = 0;

    while (position < data.size()) {
        auto code = m_encoding.ReadCode(data, position);
        auto glyph = DecodeCode(code);
        result.push_back(glyph);
    }

    return result;
}

bool CompositeFont::IsVertical() const {
    return m_encoding.IsVertical();
}

FontGlyph CompositeFont::DecodeCode(const CharacterCode& code) const {
    auto cid = m_encoding.FindCID(code.value);

    FontGlyph result;
    result.advance = m_metrics.GetAdvance(cid) * GLYPH_UNIT;
    result.is_word_space = code.length == 1 && code.value == 0x20;

    auto unicode = FindUnicode(code.value);
    if (unicode.has_value()) {
        result.text = unicode.value();
    } else if (m_encoding.IsUTF16()) {
        result.text = std::u32string(1, static_cast<char32_t>(code.value));
    } else {
        SetUnmapped(result);
    }

    return result;
}

} // text
} // cli
} // vanillapdf
