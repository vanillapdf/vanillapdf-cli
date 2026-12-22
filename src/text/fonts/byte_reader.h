#ifndef _VANILLAPDF_CLI_BYTE_READER_H
#define _VANILLAPDF_CLI_BYTE_READER_H

#include <cstddef>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Reads big-endian numbers.
 *
 * Reading past the end gives zeros and marks the reader as failed, so that
 * callers need to check only once.
 */
class ByteReader {
public:
    ByteReader(std::string_view data, std::size_t position);

    /**
     * @brief Reads a number of \p size bytes.
     */
    std::size_t Read(std::size_t size);

    std::size_t GetPosition() const;
    bool HasFailed() const;

private:
    std::string_view m_data;
    std::size_t m_position = 0;
    bool m_failed = false;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_BYTE_READER_H */
