#ifndef _VANILLAPDF_CLI_CFF_INDEX_H
#define _VANILLAPDF_CLI_CFF_INDEX_H

#include "text/fonts/byte_reader.h"

#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief An INDEX of a CFF font, which is a list of data items.
 *
 * The items refer to the data the index was read from.
 */
class CFFIndex {
public:
    /**
     * @brief Reads the index at \p position and advances \p position past it.
     *
     * Returns no value when the data is malformed.
     */
    static std::optional<CFFIndex> Read(std::string_view data, std::size_t& position);

    std::size_t GetSize() const;

    /**
     * @brief The item at a position, which is empty when there is none.
     */
    std::string_view GetItem(std::size_t position) const;

private:
    static constexpr std::size_t MAXIMUM_OFFSET_SIZE = 4;

    // One offset for the start of each item, and one for the end of the last. Empty
    // when the data is malformed.
    static std::vector<std::size_t> ReadOffsets(ByteReader& reader, std::size_t count);

    // Adds the items between the offsets, returning false when any is out of bounds
    bool AddItems(std::string_view data, const std::vector<std::size_t>& offsets);

    std::vector<std::string_view> m_items;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CFF_INDEX_H */
