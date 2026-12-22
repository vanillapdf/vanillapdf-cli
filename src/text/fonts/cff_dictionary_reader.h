#ifndef _VANILLAPDF_CLI_CFF_DICTIONARY_READER_H
#define _VANILLAPDF_CLI_CFF_DICTIONARY_READER_H

#include "text/fonts/byte_reader.h"

#include <cstddef>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Reads the entries of a CFF dictionary, each an operand followed by its operator.
 *
 * Only made for entries that hold an offset: of several operands the last one is
 * kept, and negative and real numbers are read as zero.
 */
class CFFDictionaryReader {
public:
    // Operators of two bytes start with an escape byte
    static constexpr std::size_t OPERATOR_ESCAPE = 12;
    static constexpr std::size_t ESCAPED_OPERATOR_BASE = OPERATOR_ESCAPE << 8;

    explicit CFFDictionaryReader(std::string_view data);

    /**
     * @brief Moves to the next entry, returning false at the end of the dictionary.
     */
    bool ReadNext();

    std::size_t GetOperator() const;
    std::size_t GetOperand() const;

private:
    // The first byte tells what follows it. Bytes not covered are reserved.
    static constexpr std::size_t LAST_OPERATOR = 21;
    static constexpr std::size_t TWO_BYTE_INTEGER = 28;
    static constexpr std::size_t FOUR_BYTE_INTEGER = 29;
    static constexpr std::size_t REAL_NUMBER = 30;
    static constexpr std::size_t FIRST_SMALL_INTEGER = 32;
    static constexpr std::size_t LAST_SMALL_INTEGER = 246;
    static constexpr std::size_t LAST_POSITIVE_INTEGER = 250;
    static constexpr std::size_t LAST_NEGATIVE_INTEGER = 254;

    // The small integer that stands for zero
    static constexpr std::size_t SMALL_INTEGER_ZERO = 139;

    // The first number that does not fit a small integer
    static constexpr std::size_t FIRST_MEDIUM_INTEGER = 108;

    void ReadOperator(std::size_t first_byte);
    void ReadOperand(std::size_t first_byte);
    void ReadShortOperand(std::size_t first_byte);
    void SkipRealNumber();

    ByteReader m_reader;
    std::size_t m_size = 0;
    std::size_t m_operator = 0;
    std::size_t m_operand = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CFF_DICTIONARY_READER_H */
