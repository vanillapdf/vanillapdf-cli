#include "text/output/json_text_writer.h"
#include "utils/json_utils.h"

#include <nlohmann/json.hpp>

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
    auto spans = SpanBuilder::Build(page.glyphs);

    nlohmann::ordered_json result;
    result["page"] = page_number;
    result["width"] = RoundCoordinate(page.width);
    result["height"] = RoundCoordinate(page.height);
    result["rotation"] = page.rotation;
    result["text"] = FormatText(page);
    result["spans"] = CreateSpans(spans);
    WriteObject(result);
}

void JSONTextWriter::WriteMissingPage(std::size_t page_number) {
    nlohmann::ordered_json result;
    result["page"] = page_number;
    result["width"] = nullptr;
    result["height"] = nullptr;
    result["rotation"] = nullptr;
    result["text"] = nullptr;
    result["spans"] = nlohmann::ordered_json::array();
    WriteObject(result);
}

void JSONTextWriter::WriteObject(const nlohmann::ordered_json& page) {
    auto formatted = JSONUtils::FormatCompact(page);
    m_output << "    " << formatted;
}

nlohmann::ordered_json JSONTextWriter::CreateSpans(const std::vector<TextSpan>& spans) {
    // Stays an array when there is no text
    auto result = nlohmann::ordered_json::array();
    for (const auto& span : spans) {
        auto span_json = CreateSpan(span);
        result.push_back(std::move(span_json));
    }

    return result;
}

nlohmann::ordered_json JSONTextWriter::CreateSpan(const TextSpan& span) {
    nlohmann::ordered_json result;
    result["text"] = span.text;
    result["x"] = RoundCoordinate(span.x);
    result["y"] = RoundCoordinate(span.y);
    result["width"] = RoundCoordinate(span.width);
    result["height"] = RoundCoordinate(span.height);
    result["font"] = *span.font_name;
    result["size"] = RoundCoordinate(span.font_size);
    return result;
}

double JSONTextWriter::RoundCoordinate(double value) {
    // Too large to round, but such a value has no decimals anyway. Infinity and NaN
    // are written as null, as JSON has no way to write them.
    auto scaled = value * 100;
    if (!std::isfinite(scaled)) {
        return value;
    }

    auto rounded = std::round(scaled) / 100;

    // Adding zero turns a negative zero into a positive one
    return rounded + 0.0;
}

} // text
} // cli
} // vanillapdf
