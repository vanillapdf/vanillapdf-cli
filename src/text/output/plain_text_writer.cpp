#include "text/output/plain_text_writer.h"

#include <utility>

namespace vanillapdf {
namespace cli {
namespace text {

PlainTextWriter::PlainTextWriter(std::ostream& output, std::unique_ptr<TextFormatterBase> formatter)
    : TextWriterBase(output, std::move(formatter)) {
}

void PlainTextWriter::WriteSeparator() {
    m_output << '\f';
}

void PlainTextWriter::WriteContent(std::size_t /* page_number */, const PageText& page) {
    m_output << FormatText(page);
}

void PlainTextWriter::WriteMissingPage(std::size_t /* page_number */) {
}

} // text
} // cli
} // vanillapdf
