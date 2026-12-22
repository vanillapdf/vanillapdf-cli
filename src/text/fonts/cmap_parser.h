#ifndef _VANILLAPDF_CLI_CMAP_PARSER_H
#define _VANILLAPDF_CLI_CMAP_PARSER_H

#include "text/fonts/character_code.h"
#include "text/fonts/cmap.h"
#include "text/fonts/cmap_tokenizer_base.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Builds a CMap from its tokens.
 *
 * Malformed input never throws: whatever cannot be understood is skipped.
 */
class CMapParser {
public:
    /**
     * @brief Parses the data of a CMap stream.
     */
    static CMap Parse(std::string_view data);

    /**
     * @brief The tokenizer has to outlive the parser.
     */
    explicit CMapParser(CMapTokenizerBase& tokenizer);

    CMap Parse();

private:
    static bool IsDestination(const CMapToken& token);

    // The Unicode value of a bfchar or bfrange destination
    static std::u32string ToUnicode(const CMapToken& destination);

    static std::optional<std::uint32_t> ToCID(const CMapToken& destination);

    // Handles an operator, given the two tokens before it
    void ProcessOperator(const std::string& name, const CMapToken& previous, const CMapToken& before_previous);

    // Each reads a section up to the operator that ends it
    void ReadCodespaceRanges();
    void ReadUnicodeCharacters();
    void ReadUnicodeRanges();
    void ReadCIDCharacters();
    void ReadCIDRanges();

    // One destination for each code of a range
    void ReadUnicodeArray(std::uint32_t code, std::uint32_t last_code);

    // Reads the next string of a section, returning false at its end
    bool ReadString(std::string& result);

    void UsePredefined(const std::string& name);

    CMapTokenizerBase& m_tokenizer;
    CMap m_result;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CMAP_PARSER_H */
