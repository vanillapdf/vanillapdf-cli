#ifndef _VANILLAPDF_CLI_TEXT_WRITER_BASE_H
#define _VANILLAPDF_CLI_TEXT_WRITER_BASE_H

#include "text/content/page_text.h"
#include "text/layout/text_formatter_base.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <ostream>
#include <string>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Writes the text of pages to a stream.
 */
class TextWriterBase {
public:
    virtual ~TextWriterBase() = default;

    virtual void Begin();

    /**
     * @brief Writes a page, which has no value when it could not be read.
     */
    void WritePage(std::size_t page_number, const std::optional<PageText>& page);

    virtual void End();

protected:
    TextWriterBase(std::ostream& output, std::unique_ptr<TextFormatterBase> formatter);

    virtual void WriteSeparator() = 0;
    virtual void WriteContent(std::size_t page_number, const PageText& page) = 0;
    virtual void WriteMissingPage(std::size_t page_number) = 0;

    std::string FormatText(const PageText& page) const;

    std::ostream& m_output;

private:
    std::unique_ptr<TextFormatterBase> m_formatter;
    bool m_first = true;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_TEXT_WRITER_BASE_H */
