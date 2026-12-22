#ifndef _VANILLAPDF_CLI_READING_ORDER_FORMATTER_H
#define _VANILLAPDF_CLI_READING_ORDER_FORMATTER_H

#include "text/layout/text_formatter_base.h"
#include "text/layout/text_line.h"

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Writes the text in the order it was drawn, one line of text per line.
 */
class ReadingOrderFormatter : public TextFormatterBase {
public:
    std::string Format(const std::vector<TextGlyph>& glyphs) const override;

private:
    static void FinishLine(TextLine& line, std::string& output);
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_READING_ORDER_FORMATTER_H */
