#include "text/layout/duplicate_glyph_filter.h"
#include "text/layout/physical_layout_formatter.h"
#include "text/layout/reading_order_formatter.h"
#include "text/layout/span_builder.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

using namespace vanillapdf::cli::text;

// Every glyph takes up this many numbers of the data
static const std::size_t NUMBER_COUNT = 6;
static const std::size_t GLYPH_SIZE = NUMBER_COUNT * sizeof(float);

// Returns false for numbers the renderer does not let through either
static bool read_glyph(const std::uint8_t* data, TextGlyph& glyph) {
    std::array<float, NUMBER_COUNT> numbers = {};
    std::memcpy(numbers.data(), data, GLYPH_SIZE);
    for (auto number : numbers) {
        if (!std::isfinite(number)) {
            return false;
        }
    }

    auto angle = static_cast<double>(numbers[5]);
    glyph.text = std::u32string(1, static_cast<char32_t>(data[0]));
    glyph.x = numbers[0];
    glyph.y = numbers[1];
    glyph.advance_x = numbers[2];
    glyph.advance_y = numbers[3];
    glyph.font_size = std::abs(numbers[4]);
    glyph.direction_x = std::cos(angle);
    glyph.direction_y = std::sin(angle);
    return true;
}

// The data is a list of glyphs with any position, size and direction
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    static const auto font_name = std::make_shared<const std::string>("Fuzz");

    std::vector<TextGlyph> glyphs;
    for (std::size_t position = 0; position + GLYPH_SIZE <= size; position += GLYPH_SIZE) {
        TextGlyph glyph;
        glyph.font_name = font_name;
        if (read_glyph(data + position, glyph)) {
            glyphs.push_back(glyph);
        }
    }

    auto filtered = DuplicateGlyphFilter::Filter(glyphs);
    ReadingOrderFormatter().Format(filtered);
    PhysicalLayoutFormatter().Format(filtered);
    SpanBuilder::Build(filtered);
    return 0;
}
