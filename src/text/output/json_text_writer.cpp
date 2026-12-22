#include "text/output/json_text_writer.h"
#include "utils/json.h"

#include <fmt/format.h>

#include <cmath>
#include <utility>

namespace vanillapdf {
namespace cli {
namespace text {

JSONTextWriter::JSONTextWriter(std::ostream& output, std::unique_ptr<TextFormatterBase> formatter)
    : TextWriterBase(output, std::move(formatter)) {
}

void JSONTextWriter::Begin() {
    m_output << "{\n  \"pages\": [\n";
}

void JSONTextWriter::End() {
    m_output << "\n  ]\n}\n";
}

void JSONTextWriter::WriteSeparator() {
    m_output << ",\n";
}

void JSONTextWriter::WriteContent(std::size_t page_number, const PageText& page) {
    auto text = FormatText(page);
    auto spans = SpanBuilder::Build(page.glyphs);

    m_output << "    {\n";
    m_output << "      \"page\": " << page_number << ",\n";
    m_output << "      \"width\": " << FormatCoordinate(page.width) << ",\n";
    m_output << "      \"height\": " << FormatCoordinate(page.height) << ",\n";
    m_output << "      \"rotation\": " << page.rotation << ",\n";
    m_output << "      \"text\": " << json_escape(text) << ",\n";
    m_output << "      \"spans\": ";
    WriteSpans(spans);
    m_output << "\n    }";
}

void JSONTextWriter::WriteMissingPage(std::size_t page_number) {
    m_output << "    {\n";
    m_output << "      \"page\": " << page_number << ",\n";
    m_output << "      \"width\": null,\n";
    m_output << "      \"height\": null,\n";
    m_output << "      \"rotation\": null,\n";
    m_output << "      \"text\": null,\n";
    m_output << "      \"spans\": []\n";
    m_output << "    }";
}

void JSONTextWriter::WriteSpans(const std::vector<TextSpan>& spans) {
    if (spans.empty()) {
        m_output << "[]";
        return;
    }

    const char* separator = "[\n";
    for (const auto& span : spans) {
        m_output << separator;
        WriteSpan(span);
        separator = ",\n";
    }

    m_output << "\n      ]";
}

void JSONTextWriter::WriteSpan(const TextSpan& span) {
    m_output << "        {\"text\": " << json_escape(span.text);
    m_output << ", \"x\": " << FormatCoordinate(span.x);
    m_output << ", \"y\": " << FormatCoordinate(span.y);
    m_output << ", \"width\": " << FormatCoordinate(span.width);
    m_output << ", \"height\": " << FormatCoordinate(span.height);
    m_output << ", \"font\": " << json_escape(*span.font_name);
    m_output << ", \"size\": " << FormatCoordinate(span.font_size) << "}";
}

std::string JSONTextWriter::FormatCoordinate(double value) {
    // JSON has no way to write these
    if (!std::isfinite(value)) {
        return "null";
    }

    // Too large to round, but such a value has no decimals anyway
    auto scaled = value * 100;
    if (!std::isfinite(scaled)) {
        return fmt::format("{}", value);
    }

    auto rounded = std::round(scaled) / 100;

    // Adding zero turns a negative zero into a positive one
    return fmt::format("{}", rounded + 0.0);
}

} // text
} // cli
} // vanillapdf
