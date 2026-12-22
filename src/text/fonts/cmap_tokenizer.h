#ifndef _VANILLAPDF_CLI_CMAP_TOKENIZER_H
#define _VANILLAPDF_CLI_CMAP_TOKENIZER_H

#include "text/fonts/cmap_tokenizer_base.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Splits the data of a CMap, which is written in PostScript, into tokens.
 */
class CMapTokenizer : public CMapTokenizerBase {
public:
    explicit CMapTokenizer(std::string_view data);

    CMapToken Next() override;

private:
    static bool IsWhitespace(char character);
    static bool IsDelimiter(char character);

    // The value of a hexadecimal digit, or -1 for any other character
    static int GetHexadecimalValue(char digit);

    void SkipWhitespaceAndComments();
    CMapToken ReadDelimitedToken(char delimiter);
    CMapToken ReadRegularToken();

    std::string ReadRegularCharacters();
    std::string ReadLiteralString();
    std::string ReadHexadecimalString();

    std::string_view m_data;
    std::size_t m_position = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CMAP_TOKENIZER_H */
