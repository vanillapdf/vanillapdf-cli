#include "text/fonts/document_font_base.h"
#include "text/fonts/cmap_parser.h"
#include "text/fonts/font_metrics.h"
#include "utils/object_utils.h"
#include "utils/unicode_utils.h"

#include <algorithm>

namespace vanillapdf {
namespace cli {
namespace text {

DocumentFontBase::DocumentFontBase(DictionaryObjectHandle* dictionary) {
    auto name = LoadName(dictionary);
    m_name = std::make_shared<const std::string>(name);
    LoadToUnicode(dictionary);
}

std::string DocumentFontBase::LoadName(DictionaryObjectHandle* dictionary) {
    auto base_font = ObjectUtils::FindName(dictionary, "BaseFont");
    if (!base_font.has_value()) {
        // Type3 fonts have no /BaseFont, and at most an optional /Name
        base_font = ObjectUtils::FindName(dictionary, "Name");
    }

    auto full_name = base_font.value_or("");
    auto name = FontMetrics::StripSubsetTag(full_name);

    // Names are UTF-8 by convention only
    return UnicodeUtils::SanitizeUTF8(name);
}

void DocumentFontBase::LoadToUnicode(DictionaryObjectHandle* dictionary) {
    auto to_unicode = ObjectUtils::FindObject(dictionary, "ToUnicode");
    auto data = ObjectUtils::ToStreamData(to_unicode);
    if (data.has_value()) {
        m_to_unicode = CMapParser::Parse(data.value());
        return;
    }

    m_codes_are_unicode = ObjectUtils::ToName(to_unicode).has_value();
}

bool DocumentFontBase::IsVertical() const {
    return false;
}

double DocumentFontBase::GetHeight() const {
    return 1;
}

std::shared_ptr<const std::string> DocumentFontBase::GetName() const {
    return m_name;
}

std::optional<std::string> DocumentFontBase::GetProblem() const {
    return std::nullopt;
}

std::optional<std::u32string> DocumentFontBase::FindUnicode(std::uint32_t code) const {
    std::optional<std::u32string> result;
    if (m_to_unicode.has_value()) {
        result = m_to_unicode->FindUnicode(code);
    } else if (m_codes_are_unicode) {
        result = std::u32string(1, static_cast<char32_t>(code));
    }

    if (!result.has_value() || !IsMeaningful(result.value())) {
        return std::nullopt;
    }

    return result;
}

void DocumentFontBase::SetUnmapped(FontGlyph& glyph) {
    glyph.text = std::u32string(1, UnicodeUtils::REPLACEMENT_CHARACTER);
    glyph.is_unmapped = true;
}

// Producers write null, replacement and private use characters for glyphs they do
// not know the character of
bool DocumentFontBase::IsMeaningful(const std::u32string& text) {
    return std::any_of(text.begin(), text.end(), [](char32_t code_point) {
        return code_point != 0 && code_point != UnicodeUtils::REPLACEMENT_CHARACTER
            && !UnicodeUtils::IsPrivateUse(code_point);
    });
}

} // text
} // cli
} // vanillapdf
