#ifndef _VANILLAPDF_CLI_DUPLICATE_GLYPH_FILTER_H
#define _VANILLAPDF_CLI_DUPLICATE_GLYPH_FILTER_H

#include "text/layout/text_glyph.h"

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Drops glyphs drawn again at nearly the same place.
 *
 * This is how some producers imitate bold text and shadows.
 */
class DuplicateGlyphFilter {
public:
    static std::vector<TextGlyph> Filter(const std::vector<TextGlyph>& glyphs);

private:
    // Repeated glyphs closer than this part of the font size are duplicates
    static constexpr double DUPLICATE_DISTANCE = 0.1;

    // The page is divided into cells, so that only close glyphs are compared. Every level
    // has cells of twice the size, for larger glyphs whose copies can be farther apart.
    static constexpr double CELL_SIZE = 2.0;
    static constexpr double MAXIMUM_CELL = 100000;
    static constexpr int MAXIMUM_LEVEL = 10;

    // Tiny print can have thousands of the same letter in a cell. Copies are drawn right
    // after the original, so comparing with the latest ones is enough.
    static constexpr std::size_t MAXIMUM_COMPARISONS = 64;

    // The first level with cells that are not smaller than the distance of a copy
    static int GetLevel(const TextGlyph& glyph);

    static double GetCellSize(int level);
    static std::int64_t ToCell(double coordinate, int level);
    static std::uint64_t GetCellKey(char32_t character, int level, std::int64_t column, std::int64_t row);
    static bool CanBeDuplicate(const TextGlyph& glyph);
    static bool IsDuplicate(const TextGlyph& first, const TextGlyph& second);

    void Add(const TextGlyph& glyph);
    bool HasDuplicate(const TextGlyph& glyph) const;
    bool HasDuplicateInLevel(const TextGlyph& glyph, int level) const;
    bool HasDuplicateInCell(const TextGlyph& glyph, std::uint64_t key) const;

    std::vector<TextGlyph> m_glyphs;

    // Positions in m_glyphs by character, level and cell
    std::unordered_map<std::uint64_t, std::vector<std::size_t>> m_cells;

    // The highest level that has any glyphs
    int m_highest_level = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_DUPLICATE_GLYPH_FILTER_H */
