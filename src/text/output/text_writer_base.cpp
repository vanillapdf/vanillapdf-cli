#include "text/output/text_writer_base.h"

#include <utility>

namespace vanillapdf {
namespace cli {
namespace text {

TextWriterBase::TextWriterBase(std::ostream& output, std::unique_ptr<TextFormatterBase> formatter)
    : m_output(output), m_formatter(std::move(formatter)) {
}

void TextWriterBase::Begin() {
}

void TextWriterBase::End() {
}

void TextWriterBase::WritePage(std::size_t page_number, const std::optional<PageText>& page) {
    if (!m_first) {
        WriteSeparator();
    }

    if (page.has_value()) {
        WriteContent(page_number, page.value());
    } else {
        WriteMissingPage(page_number);
    }

    m_first = false;
}

std::string TextWriterBase::FormatText(const PageText& page) const {
    return m_formatter->Format(page.glyphs);
}

} // text
} // cli
} // vanillapdf
