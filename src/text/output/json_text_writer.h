#ifndef _VANILLAPDF_CLI_JSON_TEXT_WRITER_H
#define _VANILLAPDF_CLI_JSON_TEXT_WRITER_H

#include "text/layout/span_builder.h"
#include "text/output/text_writer_base.h"

#include <nlohmann/json_fwd.hpp>

#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Writes the text of each page as JSON, together with its positioned spans.
 */
class JSONTextWriter : public TextWriterBase {
public:
    JSONTextWriter(std::ostream& output, std::unique_ptr<TextFormatterBase> formatter);

    void Begin() override;
    void End() override;

protected:
    void WriteSeparator() override;
    void WriteContent(std::size_t page_number, const PageText& page) override;

    // Has the same keys as any other page, with null values
    void WriteMissingPage(std::size_t page_number) override;

private:
    // Two decimals are far below what is visible, and keep the output readable
    static double RoundCoordinate(double value);

    static nlohmann::ordered_json CreateSpans(const std::vector<TextSpan>& spans);
    static nlohmann::ordered_json CreateSpan(const TextSpan& span);

    // On a single line, as a page can have thousands of coordinates. Pages are written one
    // by one, so that a large document is not kept in memory.
    void WriteObject(const nlohmann::ordered_json& page);
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_JSON_TEXT_WRITER_H */
