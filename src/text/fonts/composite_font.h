#ifndef _VANILLAPDF_CLI_COMPOSITE_FONT_H
#define _VANILLAPDF_CLI_COMPOSITE_FONT_H

#include "text/fonts/cmap.h"
#include "text/fonts/composite_font_metrics.h"
#include "text/fonts/document_font_base.h"

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief A Type0 font, with codes of one or more bytes.
 */
class CompositeFont : public DocumentFontBase {
public:
    explicit CompositeFont(DictionaryObjectHandle* dictionary);

    FontGlyph DecodeNext(std::string_view data, std::size_t& position) const override;
    bool IsVertical() const override;
    std::optional<std::string> GetProblem() const override;

private:
    static CMap LoadEncoding(DictionaryObjectHandle* dictionary);
    static CompositeFontMetrics LoadMetrics(DictionaryObjectHandle* dictionary, bool is_vertical);

    FontGlyph DecodeCode(const CharacterCode& code) const;

    CMap m_encoding;
    CompositeFontMetrics m_metrics;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_COMPOSITE_FONT_H */
