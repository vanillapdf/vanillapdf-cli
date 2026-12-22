#ifndef _VANILLAPDF_CLI_FONT_PROGRAM_BASE_H
#define _VANILLAPDF_CLI_FONT_PROGRAM_BASE_H

#include "text/fonts/encoding_tables.h"

#include <optional>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief A font embedded in a document.
 */
class FontProgramBase {
public:
    virtual ~FontProgramBase() = default;

    /**
     * @brief The encoding built into the font.
     *
     * Gives no value when the data is malformed or has no encoding.
     */
    virtual std::optional<GlyphNames> ReadEncoding() = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_FONT_PROGRAM_BASE_H */
