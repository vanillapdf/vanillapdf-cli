#ifndef _VANILLAPDF_CLI_CFF_TOP_DICTIONARY_H
#define _VANILLAPDF_CLI_CFF_TOP_DICTIONARY_H

#include <cstddef>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief The top dictionary of a CFF font, which tells where its parts are.
 *
 * All offsets are from the start of the font program.
 */
class CFFTopDictionary {
public:
    CFFTopDictionary() = default;
    explicit CFFTopDictionary(std::string_view data);

    std::size_t GetCharsetOffset() const;
    std::size_t GetEncodingOffset() const;
    std::size_t GetCharstringsOffset() const;

    /**
     * @brief The font is made for a composite font, and has no encoding.
     */
    bool IsCIDFont() const;

private:
    static constexpr std::size_t OPERATOR_CHARSET = 15;
    static constexpr std::size_t OPERATOR_ENCODING = 16;
    static constexpr std::size_t OPERATOR_CHARSTRINGS = 17;
    static constexpr std::size_t ESCAPED_OPERATOR_CID_FONT = 30;

    std::size_t m_charset_offset = 0;
    std::size_t m_encoding_offset = 0;
    std::size_t m_charstrings_offset = 0;
    bool m_cid_font = false;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CFF_TOP_DICTIONARY_H */
