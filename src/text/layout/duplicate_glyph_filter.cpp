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

    auto column = ToCell(glyph.x);
    auto row = ToCell(glyph.y);
    auto key = GetCellKey(glyph.text[0], column, row);
    m_cells[key].push_back(m_glyphs.size());
    m_glyphs.push_back(glyph);
}

// Without a usable width, repeated letters cannot be told from duplicates
bool DuplicateGlyphFilter::CanBeDuplicate(const TextGlyph& glyph) {
    auto advance = std::abs(glyph.GetAdvanceLength());
    return !glyph.IsBlank() && !(advance < GlyphTransition::WORD_GAP * glyph.font_size);
}

// A duplicate can be on the other side of a cell border
bool DuplicateGlyphFilter::HasDuplicate(const TextGlyph& glyph) const {
    auto column = ToCell(glyph.x);
    auto row = ToCell(glyph.y);

    for (auto i = column - 1; i <= column + 1; i++) {
        for (auto j = row - 1; j <= row + 1; j++) {
            auto key = GetCellKey(glyph.text[0], i, j);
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

std::int64_t DuplicateGlyphFilter::ToCell(double coordinate) {
    // Limited so that the conversion is defined for any coordinate
    auto cell = std::clamp(coordinate / CELL_SIZE, -MAXIMUM_CELL, MAXIMUM_CELL);
    return static_cast<std::int64_t>(std::floor(cell));
}

std::uint64_t DuplicateGlyphFilter::GetCellKey(char32_t character, std::int64_t column, std::int64_t row) {
    auto column_bits = static_cast<std::uint64_t>(column) & 0xFFFFF;
    auto row_bits = static_cast<std::uint64_t>(row) & 0xFFFFF;
    return (static_cast<std::uint64_t>(character) << 40) | (column_bits << 20) | row_bits;
}

} // text
} // cli
} // vanillapdf
