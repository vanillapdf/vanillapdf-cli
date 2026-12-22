#include "text/layout.h"
#include "utils/unicode.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace vanillapdf {
namespace cli {

namespace {

// All thresholds are relative to the font size

// A wider gap between two characters separates words. Word spaces are rarely
// below 0.2, and kerning rarely above 0.1.
const double WORD_GAP = 0.15;

// A wider gap separates unrelated text, such as table columns
const double COLUMN_GAP = 1.0;

// A larger baseline shift starts a new line. Superscripts stay below it.
const double LINE_SHIFT = 0.5;

// Moving further back than this starts a new line
const double BACKWARD_SHIFT = 1.0;

// Repeated glyphs closer than this are duplicates
const double DUPLICATE_DISTANCE = 0.1;

// The part of a line above the baseline, as fonts do not reliably specify it
const double ASCENT = 0.8;

// The characters of a line of text are never narrower than this on average
const double MINIMUM_GRID_WIDTH = 0.25;

// In points, for pages with hardly anything but tiny print
const double MINIMUM_GRID_POINTS = 1.5;

const double MINIMUM_FONT_SIZE = 0.01;
const double SAME_DIRECTION_COSINE = 0.95;
const double DUPLICATE_CELL_SIZE = 2.0;
const double LINE_HEIGHT = 1.2;
const int MAXIMUM_BLANK_LINES = 2;

// A wider line can only come from broken coordinates
const std::size_t MAXIMUM_LINE_LENGTH = 1000;

// How a glyph continues the one before it
enum class Transition {
    Adjacent,
    Word,
    Column,
    Line,
};

bool is_space(char32_t code_point) {
    return code_point <= 0x20 || code_point == 0xA0 || code_point == 0x3000
        || (code_point >= 0x2000 && code_point <= 0x200A);
}

bool is_blank(const TextGlyph& glyph) {
    return std::all_of(glyph.text.begin(), glyph.text.end(), is_space);
}

bool has_same_direction(const TextGlyph& first, const TextGlyph& second) {
    auto cosine = first.direction_x * second.direction_x + first.direction_y * second.direction_y;
    return cosine >= SAME_DIRECTION_COSINE;
}

double advance_length(const TextGlyph& glyph) {
    return glyph.advance_x * glyph.direction_x + glyph.advance_y * glyph.direction_y;
}

double glyph_size(const TextGlyph& glyph) {
    return std::max(glyph.font_size, MINIMUM_FONT_SIZE);
}

Transition classify_transition(const TextGlyph& previous, const TextGlyph& next) {
    if (!has_same_direction(previous, next)) {
        return Transition::Line;
    }

    auto delta_x = next.x - previous.x;
    auto delta_y = next.y - previous.y;
    auto along = delta_x * previous.direction_x + delta_y * previous.direction_y;
    auto across = delta_y * previous.direction_x - delta_x * previous.direction_y;

    // The larger size, so that superscripts stay on the line
    auto previous_size = glyph_size(previous);
    auto next_size = glyph_size(next);
    auto size = std::max(previous_size, next_size);
    if (std::abs(across) > LINE_SHIFT * size || along < -BACKWARD_SHIFT * size) {
        return Transition::Line;
    }

    auto gap = along - advance_length(previous);
    if (gap > COLUMN_GAP * size) {
        return Transition::Column;
    }

    // The smaller size, so that a small word space is still noticed
    if (gap > WORD_GAP * std::min(previous_size, next_size)) {
        return Transition::Word;
    }

    return Transition::Adjacent;
}

// Append text with runs of white space reduced to one space, none leading
void append_collapsed(std::u32string_view text, std::u32string& line) {
    for (auto code_point : text) {
        if (!is_space(code_point)) {
            line.push_back(code_point);
        } else if (!line.empty() && line.back() != U' ') {
            line.push_back(U' ');
        }
    }
}

void trim_end(std::u32string& line) {
    while (!line.empty() && line.back() == U' ') {
        line.pop_back();
    }
}

std::string finish_line(std::u32string line) {
    trim_end(line);
    auto expanded = expand_ligatures(line);
    return to_utf8(expanded);
}

// Text on one line without a wide gap. Positions are along the writing
// direction and across it, which for horizontal text are x and y.
struct Segment {
    std::u32string text;
    double start = 0;
    double end = 0;
    double baseline = 0;
    double size = 0;
};

// Glyphs with one writing direction, laid out independently of the others
struct DirectionGroup {
    TextGlyph reference;
    std::vector<TextGlyph> glyphs;
};

struct Line {
    double baseline = 0;
    double size = 0;
    std::vector<Segment> segments;
};

std::vector<Segment> build_segments(const DirectionGroup& group) {
    std::vector<Segment> result;
    const TextGlyph* previous = nullptr;

    for (const auto& glyph : group.glyphs) {
        auto along = glyph.x * group.reference.direction_x + glyph.y * group.reference.direction_y;
        auto across = glyph.y * group.reference.direction_x - glyph.x * group.reference.direction_y;

        auto transition = Transition::Line;
        if (previous != nullptr) {
            transition = classify_transition(*previous, glyph);
        }

        if (transition == Transition::Line || transition == Transition::Column) {
            // White space at the start would shift the text on the character grid
            if (is_blank(glyph)) {
                previous = nullptr;
                continue;
            }

            Segment segment;
            segment.start = along;
            segment.end = along;
            segment.baseline = across;
            result.push_back(segment);
        }

        auto& segment = result.back();
        if (transition == Transition::Word) {
            append_collapsed(U" ", segment.text);
        }

        append_collapsed(glyph.text, segment.text);
        segment.end = std::max(segment.end, along + advance_length(glyph));
        segment.size = std::max(segment.size, glyph_size(glyph));
        previous = &glyph;
    }

    for (auto& segment : result) {
        trim_end(segment.text);
        segment.text = expand_ligatures(segment.text);
    }

    return result;
}

std::vector<Line> build_lines(std::vector<Segment> segments) {
    std::stable_sort(segments.begin(), segments.end(),
        [](const Segment& left, const Segment& right) { return left.baseline < right.baseline; });

    std::vector<Line> result;
    for (const auto& segment : segments) {
        bool is_new_line = result.empty();
        if (!is_new_line) {
            const auto& line = result.back();
            auto size = std::min(line.size, segment.size);
            is_new_line = segment.baseline - line.baseline > LINE_SHIFT * size;
        }

        if (is_new_line) {
            Line line;
            line.baseline = segment.baseline;
            line.size = segment.size;
            result.push_back(line);
        }

        auto& line = result.back();
        line.size = std::max(line.size, segment.size);
        line.segments.push_back(segment);
    }

    for (auto& line : result) {
        std::stable_sort(line.segments.begin(), line.segments.end(),
            [](const Segment& left, const Segment& right) { return left.start < right.start; });
    }

    return result;
}

// The font size that half of the text does not exceed
double median_size(std::vector<Segment> segments) {
    std::sort(segments.begin(), segments.end(),
        [](const Segment& left, const Segment& right) { return left.size < right.size; });

    std::size_t total = 0;
    for (const auto& segment : segments) {
        total += segment.text.size();
    }

    std::size_t passed = 0;
    for (const auto& segment : segments) {
        passed += segment.text.size();
        if (passed * 2 >= total) {
            return segment.size;
        }
    }

    return segments.back().size;
}

// The width of a column of the character grid. Taken from dense text, as that is
// what would otherwise run into the column next to it. Tiny print and overlapping
// text are denser than that, and would stretch the whole page.
double grid_character_width(std::vector<Segment> segments) {
    auto character_width = [](const Segment& segment) {
        return (segment.end - segment.start) / static_cast<double>(segment.text.size());
    };

    std::sort(segments.begin(), segments.end(), [&](const Segment& left, const Segment& right) {
        return character_width(left) < character_width(right);
    });

    std::size_t total = 0;
    for (const auto& segment : segments) {
        total += segment.text.size();
    }

    auto size = median_size(segments);
    auto minimum = std::max(MINIMUM_GRID_WIDTH * size, MINIMUM_GRID_POINTS);
    std::size_t passed = 0;
    for (const auto& segment : segments) {
        passed += segment.text.size();
        auto width = character_width(segment);
        if (width >= minimum && passed * 10 >= total) {
            return width;
        }
    }

    return minimum;
}

void append_group_layout(const DirectionGroup& group, std::string& output) {
    auto segments = build_segments(group);
    if (segments.empty()) {
        return;
    }

    auto leftmost = std::min_element(segments.begin(), segments.end(),
        [](const Segment& left, const Segment& right) { return left.start < right.start; });
    auto margin = leftmost->start;
    auto character_width = grid_character_width(segments);
    auto lines = build_lines(segments);

    const Line* previous = nullptr;
    for (const auto& line : lines) {
        if (previous != nullptr) {
            auto distance = (line.baseline - previous->baseline) / (LINE_HEIGHT * std::max(line.size, previous->size));
            auto blank_lines = std::clamp(distance - 0.5, 0.0, static_cast<double>(MAXIMUM_BLANK_LINES));
            output.append(static_cast<std::size_t>(blank_lines), '\n');
        }

        std::u32string text;
        const Segment* left_neighbour = nullptr;
        for (const auto& segment : line.segments) {
            auto column = std::max((segment.start - margin) / character_width, 0.0);
            auto column_converted = static_cast<std::size_t>(
                std::min(std::round(column), static_cast<double>(MAXIMUM_LINE_LENGTH)));

            if (text.size() < column_converted) {
                text.resize(column_converted, U' ');
            } else if (left_neighbour != nullptr
                && segment.start - left_neighbour->end > WORD_GAP * segment.size) {
                text.push_back(U' ');
            }

            text += segment.text;
            left_neighbour = &segment;
        }

        output += to_utf8(text);
        output.push_back('\n');
        previous = &line;
    }
}

std::uint64_t duplicate_cell_key(char32_t character, std::int64_t column, std::int64_t row) {
    auto column_bits = static_cast<std::uint64_t>(column) & 0xFFFFF;
    auto row_bits = static_cast<std::uint64_t>(row) & 0xFFFFF;
    return (static_cast<std::uint64_t>(character) << 40) | (column_bits << 20) | row_bits;
}

std::int64_t to_cell(double coordinate) {
    // Limited so that the conversion is defined for any coordinate
    auto cell = std::clamp(coordinate / DUPLICATE_CELL_SIZE, -100000.0, 100000.0);
    return static_cast<std::int64_t>(std::floor(cell));
}

bool is_duplicate(const TextGlyph& first, const TextGlyph& second) {
    auto limit = DUPLICATE_DISTANCE * std::min(first.font_size, second.font_size);
    return first.text == second.text
        && std::abs(first.x - second.x) < limit
        && std::abs(first.y - second.y) < limit
        && has_same_direction(first, second);
}

// The box around a run from its first to its last glyph, for any direction
void set_bounding_box(const TextGlyph& first, const TextGlyph& last, TextSpan& span) {
    auto end_x = last.x + last.advance_x;
    auto end_y = last.y + last.advance_y;

    // Pointing from the baseline to the top of the text
    auto up_x = first.direction_y * span.font_size;
    auto up_y = -first.direction_x * span.font_size;

    auto corners_x = {
        first.x + up_x * ASCENT, first.x - up_x * (1 - ASCENT),
        end_x + up_x * ASCENT, end_x - up_x * (1 - ASCENT),
    };
    auto corners_y = {
        first.y + up_y * ASCENT, first.y - up_y * (1 - ASCENT),
        end_y + up_y * ASCENT, end_y - up_y * (1 - ASCENT),
    };

    span.x = std::min(corners_x);
    span.y = std::min(corners_y);
    span.width = std::max(corners_x) - span.x;
    span.height = std::max(corners_y) - span.y;
}

} // namespace

std::vector<TextGlyph> remove_duplicate_glyphs(const std::vector<TextGlyph>& glyphs) {
    std::vector<TextGlyph> result;
    result.reserve(glyphs.size());

    // Indexes into result by character and position, so only close ones are compared
    std::unordered_map<std::uint64_t, std::vector<std::size_t>> cells;

    for (const auto& glyph : glyphs) {
        // Without a usable width, repeated letters cannot be told from duplicates
        auto advance = std::abs(advance_length(glyph));
        if (glyph.text.empty() || is_blank(glyph) || advance < WORD_GAP * glyph.font_size) {
            result.push_back(glyph);
            continue;
        }

        auto column = to_cell(glyph.x);
        auto row = to_cell(glyph.y);
        bool duplicate = false;

        for (std::int64_t i = column - 1; i <= column + 1 && !duplicate; i++) {
            for (std::int64_t j = row - 1; j <= row + 1 && !duplicate; j++) {
                auto key = duplicate_cell_key(glyph.text[0], i, j);
                auto cell = cells.find(key);
                if (cell == cells.end()) {
                    continue;
                }

                duplicate = std::any_of(cell->second.begin(), cell->second.end(),
                    [&](std::size_t index) { return is_duplicate(result[index], glyph); });
            }
        }

        if (duplicate) {
            continue;
        }

        auto key = duplicate_cell_key(glyph.text[0], column, row);
        cells[key].push_back(result.size());
        result.push_back(glyph);
    }

    return result;
}

std::string format_reading_order(const std::vector<TextGlyph>& glyphs) {
    std::string result;
    std::u32string line;
    const TextGlyph* previous = nullptr;

    for (const auto& glyph : glyphs) {
        auto transition = Transition::Adjacent;
        if (previous != nullptr) {
            transition = classify_transition(*previous, glyph);
        }

        if (transition == Transition::Line) {
            auto finished = finish_line(line);
            if (!finished.empty()) {
                result += finished + "\n";
            }

            line.clear();
        } else if (transition != Transition::Adjacent) {
            append_collapsed(U" ", line);
        }

        append_collapsed(glyph.text, line);
        previous = &glyph;
    }

    auto finished = finish_line(line);
    if (!finished.empty()) {
        result += finished + "\n";
    }

    return result;
}

std::string format_physical_layout(const std::vector<TextGlyph>& glyphs) {
    std::vector<DirectionGroup> groups;

    for (const auto& glyph : glyphs) {
        auto group = std::find_if(groups.begin(), groups.end(),
            [&](const DirectionGroup& candidate) { return has_same_direction(candidate.reference, glyph); });

        if (group == groups.end()) {
            DirectionGroup new_group;
            new_group.reference = glyph;
            groups.push_back(new_group);
            group = groups.end() - 1;
        }

        group->glyphs.push_back(glyph);
    }

    // The main text first, rotated notes after it
    std::stable_sort(groups.begin(), groups.end(),
        [](const DirectionGroup& left, const DirectionGroup& right) {
            return left.glyphs.size() > right.glyphs.size();
        });

    std::string result;
    for (const auto& group : groups) {
        if (!result.empty()) {
            result.push_back('\n');
        }

        append_group_layout(group, result);
    }

    return result;
}

std::vector<TextSpan> build_spans(const std::vector<TextGlyph>& glyphs) {
    std::vector<TextSpan> result;
    std::u32string text;
    const TextGlyph* first = nullptr;
    const TextGlyph* last = nullptr;

    auto finish_span = [&]() {
        if (first == nullptr) {
            return;
        }

        TextSpan span;
        span.text = finish_line(text);
        span.font_size = first->font_size;
        span.font_name = first->font_name;
        if (!span.text.empty()) {
            set_bounding_box(*first, *last, span);
            result.push_back(span);
        }

        text.clear();
        first = nullptr;
    };

    for (const auto& glyph : glyphs) {
        auto transition = Transition::Line;
        if (first != nullptr) {
            transition = classify_transition(*last, glyph);
            bool same_font = first->font_name == glyph.font_name
                && std::abs(first->font_size - glyph.font_size) < MINIMUM_FONT_SIZE;
            if (!same_font) {
                transition = Transition::Line;
            }
        }

        if (transition == Transition::Line || transition == Transition::Column) {
            finish_span();
        } else if (transition == Transition::Word) {
            append_collapsed(U" ", text);
        }

        // White space only counts between other characters
        if (is_blank(glyph)) {
            append_collapsed(glyph.text, text);
            continue;
        }

        if (first == nullptr) {
            first = &glyph;
        }

        append_collapsed(glyph.text, text);
        last = &glyph;
    }

    finish_span();
    return result;
}

} // cli
} // vanillapdf
