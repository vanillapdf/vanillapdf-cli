#include "text/layout/physical_layout_formatter.h"
#include "text/layout/glyph_transition.h"
#include "text/layout/segment_builder.h"
#include "utils/unicode_utils.h"

#include <algorithm>

namespace vanillapdf {
namespace cli {
namespace text {

std::string PhysicalLayoutFormatter::Format(const std::vector<TextGlyph>& glyphs) const {
    std::string result;
    auto groups = GroupByDirection(glyphs);

    for (const auto& group : groups) {
        if (!result.empty()) {
            result.push_back('\n');
        }

        result += FormatGroup(group);
    }

    return result;
}

std::vector<PhysicalLayoutFormatter::DirectionGroup> PhysicalLayoutFormatter::GroupByDirection(
    const std::vector<TextGlyph>& glyphs) {
    std::vector<DirectionGroup> result;

    for (const auto& glyph : glyphs) {
        auto group = std::find_if(result.begin(), result.end(),
            [&](const DirectionGroup& candidate) { return candidate.front().HasSameDirection(glyph); });

        if (group == result.end()) {
            result.push_back(DirectionGroup(1, glyph));
        } else {
            group->push_back(glyph);
        }
    }

    std::stable_sort(result.begin(), result.end(),
        [](const DirectionGroup& left, const DirectionGroup& right) { return left.size() > right.size(); });

    return result;
}

std::string PhysicalLayoutFormatter::FormatGroup(const DirectionGroup& group) {
    std::string result;
    auto segments = SegmentBuilder::Build(group);
    if (segments.empty()) {
        return result;
    }

    CharacterGrid grid(segments);
    auto rows = TextRow::Build(segments);
    const TextRow* previous = nullptr;

    for (const auto& row : rows) {
        if (previous != nullptr) {
            auto blank_lines = CountBlankLines(*previous, row);
            result.append(blank_lines, '\n');
        }

        result += FormatRow(row, grid);
        result.push_back('\n');
        previous = &row;
    }

    return result;
}

std::string PhysicalLayoutFormatter::FormatRow(const TextRow& row, const CharacterGrid& grid) {
    std::u32string line;
    const TextSegment* previous = nullptr;

    for (const auto& segment : row.GetSegments()) {
        auto column = grid.GetColumn(segment);
        if (line.size() < column) {
            line.resize(column, U' ');
        } else if (previous != nullptr && IsSeparated(*previous, segment)) {
            line.push_back(U' ');
        }

        line += segment.text;
        previous = &segment;
    }

    return UnicodeUtils::ToUTF8(line);
}

std::size_t PhysicalLayoutFormatter::CountBlankLines(const TextRow& previous, const TextRow& next) {
    // The next row itself takes up one line, so half a line more rounds up to a blank one
    auto blank_lines = previous.CountLinesTo(next) - 0.5;

    // Extreme coordinates can give a result that is not a number, which is not above zero
    if (!(blank_lines > 0)) {
        return 0;
    }

    auto limited_blank_lines = std::min(blank_lines, MAXIMUM_BLANK_LINES);
    return static_cast<std::size_t>(limited_blank_lines);
}

bool PhysicalLayoutFormatter::IsSeparated(const TextSegment& left, const TextSegment& right) {
    auto gap = right.start - left.end;
    return gap > GlyphTransition::WORD_GAP * right.size;
}

} // text
} // cli
} // vanillapdf
