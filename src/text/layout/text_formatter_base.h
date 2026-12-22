#ifndef _VANILLAPDF_CLI_TEXT_FORMATTER_BASE_H
#define _VANILLAPDF_CLI_TEXT_FORMATTER_BASE_H

#include "text/layout/text_glyph.h"

#include <string>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Turns the glyphs of a page into UTF-8 text.
 */
class TextFormatterBase {
public:
    virtual ~TextFormatterBase() = default;

    virtual std::string Format(const std::vector<TextGlyph>& glyphs) const = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_TEXT_FORMATTER_BASE_H */
