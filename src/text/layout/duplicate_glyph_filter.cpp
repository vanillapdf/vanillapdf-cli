#include "text/layout/duplicate_glyph_filter.h"
#include "text/layout/glyph_transition.h"

#include <algorithm>
#include <cmath>

namespace vanillapdf {
namespace cli {
namespace text {

std::vector<TextGlyph> DuplicateGlyphFilter::Filter(const std::vector<TextGlyph>& glyphs) {
    DuplicateGlyphFilter filter;
    filter.m_glyphs.reserve(glyphs.size());
    for (const auto& glyph : glyphs) {
        filter.Add(glyph);
    }

    return filter.m_glyphs;
}

void DuplicateGlyphFilter::Add(const TextGlyph& glyph) {
    if (!CanBeDuplicate(glyph)) {
        m_glyphs.push_back(glyph);
        return;
    }

    if (HasDuplicate(glyph)) {
        return;
    }

    auto level = GetLevel(glyph);
    auto column = ToCell(glyph.x, level);
    auto row = ToCell(glyph.y, level);
    auto key = GetCellKey(glyph.text[0], level, column, row);
    m_highest_level = std::max(m_highest_level, level);
    m_cells[key].push_back(m_glyphs.size());
    m_glyphs.push_back(glyph);
}

// Without a usable width, repeated letters cannot be told from duplicates
bool DuplicateGlyphFilter::CanBeDuplicate(const TextGlyph& glyph) {
    auto advance = std::abs(glyph.GetAdvanceLength());
    return !glyph.IsBlank() && !(advance < GlyphTransition::WORD_GAP * glyph.font_size);
}

// The original can have another size, and so be in another level
bool DuplicateGlyphFilter::HasDuplicate(const TextGlyph& glyph) const {
    for (int level = 0; level <= m_highest_level; level++) {
        if (HasDuplicateInLevel(glyph, level)) {
            return true;
        }
    }

    return false;
}

// A duplicate can be on the other side of a cell border
bool DuplicateGlyphFilter::HasDuplicateInLevel(const TextGlyph& glyph, int level) const {
    auto column = ToCell(glyph.x, level);
    auto row = ToCell(glyph.y, level);

    for (auto i = column - 1; i <= column + 1; i++) {
        for (auto j = row - 1; j <= row + 1; j++) {
            auto key = GetCellKey(glyph.text[0], level, i, j);
            if (HasDuplicateInCell(glyph, key)) {
                return true;
            }
        }
    }

    return false;
}

bool DuplicateGlyphFilter::HasDuplicateInCell(const TextGlyph& glyph, std::uint64_t key) const {
    auto cell = m_cells.find(key);
    if (cell == m_cells.end()) {
        return false;
    }

    const auto& positions = cell->second;
    auto count = std::min(positions.size(), MAXIMUM_COMPARISONS);
    return std::any_of(positions.rbegin(), positions.rbegin() + static_cast<std::ptrdiff_t>(count),
        [&](std::size_t position) { return IsDuplicate(m_glyphs[position], glyph); });
}

bool DuplicateGlyphFilter::IsDuplicate(const TextGlyph& first, const TextGlyph& second) {
    auto limit = DUPLICATE_DISTANCE * std::min(first.font_size, second.font_size);
    return first.text == second.text
        && std::abs(first.x - second.x) < limit
        && std::abs(first.y - second.y) < limit
        && first.HasSameDirection(second);
}

int DuplicateGlyphFilter::GetLevel(const TextGlyph& glyph) {
    auto distance = DUPLICATE_DISTANCE * glyph.font_size;
    int level = 0;
    while (level < MAXIMUM_LEVEL && GetCellSize(level) < distance) {
        level += 1;
    }

    return level;
}

double DuplicateGlyphFilter::GetCellSize(int level) {
    return std::ldexp(CELL_SIZE, level);
}

std::int64_t DuplicateGlyphFilter::ToCell(double coordinate, int level) {
    // Limited so that the conversion is defined for any coordinate
    auto cell = std::clamp(coordinate / GetCellSize(level), -MAXIMUM_CELL, MAXIMUM_CELL);
    return static_cast<std::int64_t>(std::floor(cell));
}

// 4 bits for the level, 21 for the character and 18 each for the column and row, which is
// enough for MAXIMUM_CELL in both directions
std::uint64_t DuplicateGlyphFilter::GetCellKey(char32_t character, int level, std::int64_t column,
    std::int64_t row) {
    auto level_bits = static_cast<std::uint64_t>(level);
    auto character_bits = static_cast<std::uint64_t>(character);
    auto column_bits = static_cast<std::uint64_t>(column) & 0x3FFFF;
    auto row_bits = static_cast<std::uint64_t>(row) & 0x3FFFF;
    return (level_bits << 57) | (character_bits << 36) | (column_bits << 18) | row_bits;
}

} // text
} // cli
} // vanillapdf
