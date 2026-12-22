#ifndef _VANILLAPDF_CLI_ADVANCE_MAP_H
#define _VANILLAPDF_CLI_ADVANCE_MAP_H

#include <cstdint>
#include <map>
#include <optional>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Glyph advances by character identifier.
 *
 * Ranges are not expanded, so that a large one takes no more space than a small one.
 */
class AdvanceMap {
public:
    /**
     * @brief Sets the characters from \p low to \p high, replacing earlier values.
     *
     * Ranges that are empty are ignored.
     */
    void SetRange(std::uint32_t low, std::uint32_t high, double advance);

    std::optional<double> Find(std::uint32_t cid) const;

private:
    // By the first character of each range, which ends where the next one starts.
    // Characters without an advance form ranges as well.
    std::map<std::uint32_t, std::optional<double>> m_ranges;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_ADVANCE_MAP_H */
