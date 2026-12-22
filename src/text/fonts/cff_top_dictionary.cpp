#include "text/fonts/cff_top_dictionary.h"
#include "text/fonts/cff_dictionary_reader.h"

namespace vanillapdf {
namespace cli {
namespace text {

CFFTopDictionary::CFFTopDictionary(std::string_view data) {
    CFFDictionaryReader reader(data);

    while (reader.ReadNext()) {
        switch (reader.GetOperator()) {
            case OPERATOR_CHARSET:
                m_charset_offset = reader.GetOperand();
                break;
            case OPERATOR_ENCODING:
                m_encoding_offset = reader.GetOperand();
                break;
            case OPERATOR_CHARSTRINGS:
                m_charstrings_offset = reader.GetOperand();
                break;
            case CFFDictionaryReader::ESCAPED_OPERATOR_BASE + ESCAPED_OPERATOR_CID_FONT:
                m_cid_font = true;
                break;
            default:
                break;
        }
    }
}

std::size_t CFFTopDictionary::GetCharsetOffset() const {
    return m_charset_offset;
}

std::size_t CFFTopDictionary::GetEncodingOffset() const {
    return m_encoding_offset;
}

std::size_t CFFTopDictionary::GetCharstringsOffset() const {
    return m_charstrings_offset;
}

bool CFFTopDictionary::IsCIDFont() const {
    return m_cid_font;
}

} // text
} // cli
} // vanillapdf
