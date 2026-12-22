#ifndef _VANILLAPDF_CLI_PLAIN_TEXT_WRITER_H
#define _VANILLAPDF_CLI_PLAIN_TEXT_WRITER_H

#include "text/output/text_writer_base.h"

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Writes UTF-8 text with a form feed between pages.
 */
class PlainTextWriter : public TextWriterBase {
public:
    PlainTextWriter(std::ostream& output, std::unique_ptr<TextFormatterBase> formatter);

protected:
    void WriteSeparator() override;
    void WriteContent(std::size_t page_number, const PageText& page) override;
    void WriteMissingPage(std::size_t page_number) override;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_PLAIN_TEXT_WRITER_H */
