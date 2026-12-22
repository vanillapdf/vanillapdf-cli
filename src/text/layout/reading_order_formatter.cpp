#include "text/layout/reading_order_formatter.h"
#include "text/layout/glyph_transition.h"

namespace vanillapdf {
namespace cli {
namespace text {

std::string ReadingOrderFormatter::Format(const std::vector<TextGlyph>& glyphs) const {
    std::string result;
    TextLine line;
    const TextGlyph* previous = nullptr;

    for (const auto& glyph : glyphs) {
        auto transition = GlyphTransition::Type::Adjacent;
        if (previous != nullptr) {
            transition = GlyphTransition::Classify(*previous, glyph);
        }

        if (transition == GlyphTransition::Type::Line) {
            FinishLine(line, result);
        } else if (transition != GlyphTransition::Type::Adjacent) {
            line.AppendSpace();
        }

        line.Append(glyph.text);
        previous = &glyph;
    }

    FinishLine(line, result);
    return result;
}

void ReadingOrderFormatter::FinishLine(TextLine& line, std::string& output) {
    auto text = line.GetUTF8Text();
    if (!text.empty()) {
        output += text;
        output.push_back('\n');
    }

    line.Clear();
}

} // text
} // cli
} // vanillapdf
