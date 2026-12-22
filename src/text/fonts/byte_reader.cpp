#include "text/fonts/byte_reader.h"

#include <cstdint>

namespace vanillapdf {
namespace cli {
namespace text {

ByteReader::ByteReader(std::string_view data, std::size_t position) : m_data(data), m_position(position) {
}

std::size_t ByteReader::Read(std::size_t size) {
    // A larger number would overflow the result
    if (size > sizeof(std::uint32_t)) {
        m_failed = true;
        return 0;
    }

    std::uint32_t result = 0;
    for (std::size_t i = 0; i < size; i++) {
        if (m_data.size() <= m_position) {
            m_failed = true;
            return 0;
        }

        result = (result << 8) | static_cast<std::uint8_t>(m_data[m_position]);
        m_position += 1;
    }

    return result;
}

std::size_t ByteReader::GetPosition() const {
    return m_position;
}

bool ByteReader::HasFailed() const {
    return m_failed;
}

} // text
} // cli
} // vanillapdf
