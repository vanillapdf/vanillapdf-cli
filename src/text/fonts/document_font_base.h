#ifndef _VANILLAPDF_CLI_DOCUMENT_FONT_BASE_H
#define _VANILLAPDF_CLI_DOCUMENT_FONT_BASE_H

#include "text/fonts/cmap.h"
#include "text/fonts/font_base.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief What all fonts defined by a font dictionary have in common.
 */
class DocumentFontBase : public FontBase {
public:
    bool IsVertical() const override;
    double GetHeight() const override;
    std::shared_ptr<const std::string> GetName() const override;
    std::optional<std::string> GetProblem() const override;

protected:
    // Widths of all fonts but Type3 are in 1/1000 of the font size
    static constexpr double GLYPH_UNIT = 0.001;

    explicit DocumentFontBase(DictionaryObjectHandle* dictionary);

    // The text the font itself specifies for a code, unless it is meaningless
    std::optional<std::u32string> FindUnicode(std::uint32_t code) const;

    static void SetUnmapped(FontGlyph& glyph);

private:
    static std::string LoadName(DictionaryObjectHandle* dictionary);
    static bool IsMeaningful(const std::u32string& text);

    void LoadToUnicode(DictionaryObjectHandle* dictionary);

    std::shared_ptr<const std::string> m_name;
    std::optional<CMap> m_to_unicode;

    // ToUnicode is the name Identity-H, so that codes are Unicode values
    bool m_codes_are_unicode = false;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_DOCUMENT_FONT_BASE_H */
