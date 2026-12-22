#include "text/layout/text_line.h"
#include "utils/unicode_utils.h"

namespace vanillapdf {
namespace cli {
namespace text {

bool TextLine::IsSpace(char32_t code_point) {
    return code_point <= 0x20 || code_point == 0xA0 || code_point == 0x3000
        || (code_point >= 0x2000 && code_point <= 0x200A);
}

void TextLine::Append(std::u32string_view text) {
    for (auto code_point : text) {
        if (IsSpace(code_point)) {
            AppendSpace();
        } else {
            m_text.push_back(code_point);
        }
    }
}

void TextLine::AppendSpace() {
    if (!m_text.empty() && m_text.back() != U' ') {
        m_text.push_back(U' ');
    }
}

void TextLine::Clear() {
    m_text.clear();
}

std::u32string TextLine::GetText() const {
    std::u32string_view trimmed = m_text;
    if (!trimmed.empty() && trimmed.back() == U' ') {
        trimmed.remove_suffix(1);
    }

    return UnicodeUtils::ExpandLigatures(trimmed);
}

std::string TextLine::GetUTF8Text() const {
    auto text = GetText();
    return UnicodeUtils::ToUTF8(text);
}

} // text
} // cli
} // vanillapdf
