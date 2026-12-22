#include "text/fonts/cff_dictionary_reader.h"

namespace vanillapdf {
namespace cli {
namespace text {

CFFDictionaryReader::CFFDictionaryReader(std::string_view data) : m_reader(data, 0), m_size(data.size()) {
}

bool CFFDictionaryReader::ReadNext() {
    m_operand = 0;

    while (m_reader.GetPosition() < m_size && !m_reader.HasFailed()) {
        auto first_byte = m_reader.Read(1);
        if (first_byte <= LAST_OPERATOR) {
            ReadOperator(first_byte);
            return true;
        }

        ReadOperand(first_byte);
    }

    return false;
}

std::size_t CFFDictionaryReader::GetOperator() const {
    return m_operator;
}

std::size_t CFFDictionaryReader::GetOperand() const {
    return m_operand;
}

void CFFDictionaryReader::ReadOperator(std::size_t first_byte) {
    m_operator = first_byte;
    if (first_byte == OPERATOR_ESCAPE) {
        m_operator = ESCAPED_OPERATOR_BASE + m_reader.Read(1);
    }
}

void CFFDictionaryReader::ReadOperand(std::size_t first_byte) {
    switch (first_byte) {
        case TWO_BYTE_INTEGER:
            m_operand = m_reader.Read(2);
            break;
        case FOUR_BYTE_INTEGER:
            m_operand = m_reader.Read(4);
            break;
        case REAL_NUMBER:
            SkipRealNumber();
            m_operand = 0;
            break;
        default:
            ReadShortOperand(first_byte);
            break;
    }
}

// Integers that have a part of their value in the first byte
void CFFDictionaryReader::ReadShortOperand(std::size_t first_byte) {
    if (first_byte < FIRST_SMALL_INTEGER || first_byte > LAST_NEGATIVE_INTEGER) {
        return;
    }

    if (first_byte <= LAST_SMALL_INTEGER) {
        bool is_negative = first_byte < SMALL_INTEGER_ZERO;
        m_operand = is_negative ? 0 : first_byte - SMALL_INTEGER_ZERO;
        return;
    }

    auto low_byte = m_reader.Read(1);
    if (first_byte > LAST_POSITIVE_INTEGER) {
        m_operand = 0;
        return;
    }

    auto high_part = first_byte - LAST_SMALL_INTEGER - 1;
    m_operand = high_part * 256 + low_byte + FIRST_MEDIUM_INTEGER;
}

// A real number is written with one digit in every half of a byte, and ends with a
// half that has all bits set
void CFFDictionaryReader::SkipRealNumber() {
    std::size_t digits = 0;
    while (!m_reader.HasFailed() && (digits & 0x0F) != 0x0F) {
        digits = m_reader.Read(1);
    }
}

} // text
} // cli
} // vanillapdf
