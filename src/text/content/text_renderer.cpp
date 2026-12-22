#include "text/content/text_renderer.h"
#include "text/extraction_limits.h"

#include <cmath>

namespace vanillapdf {
namespace cli {
namespace text {

TextRenderer::TextRenderer(PageText& output) : m_output(output) {
}

const TextRenderer::Position& TextRenderer::GetPosition() const {
    return m_position;
}

void TextRenderer::SetPosition(const Position& position) {
    m_position = position;
}

void TextRenderer::SetLineMatrix(const Matrix& matrix) {
    m_position.line_matrix = matrix;
    m_position.text_matrix = matrix;
}

void TextRenderer::MoveLine(double x, double y) {
    auto translation = Matrix::CreateTranslation(x, y);
    auto line_matrix = translation.Then(m_position.line_matrix);
    SetLineMatrix(line_matrix);
}

void TextRenderer::ShowString(const GraphicsState& state, const std::string& data) {
    // Once the page is full, the remaining text does not have to be decoded
    if (state.font == nullptr || m_has_excessive_text) {
        return;
    }

    auto problem = state.font->GetProblem();
    if (problem.has_value()) {
        m_output.AddProblem(problem.value());
    }

    auto font_name = state.font->GetName();
    auto& statistics = m_output.fonts[*font_name];
    std::size_t position = 0;

    while (position < data.size() && !m_has_excessive_text) {
        auto glyph = state.font->DecodeNext(data, position);
        statistics.total += 1;
        if (glyph.is_unmapped) {
            statistics.unmapped += 1;
        }

        auto distance = GetDistance(state, glyph);
        AddGlyph(state, glyph, distance);
        Advance(state, distance);
    }
}

void TextRenderer::MoveBack(const GraphicsState& state, double thousandths) {
    Advance(state, -thousandths / 1000 * state.font_size);
}

bool TextRenderer::IsVertical(const GraphicsState& state) {
    return state.font != nullptr && state.font->IsVertical();
}

// The distance to the next glyph along the writing direction
double TextRenderer::GetDistance(const GraphicsState& state, const FontGlyph& glyph) {
    auto result = glyph.advance * state.font_size + state.character_spacing;
    if (glyph.is_word_space) {
        result += state.word_spacing;
    }

    return result;
}

void TextRenderer::Advance(const GraphicsState& state, double distance) {
    auto translation = IsVertical(state)
        ? Matrix::CreateTranslation(0, distance)
        : Matrix::CreateTranslation(distance * state.horizontal_scaling, 0);
    m_position.text_matrix = translation.Then(m_position.text_matrix);
}

void TextRenderer::AddGlyph(const GraphicsState& state, const FontGlyph& glyph, double distance) {
    auto to_page = m_position.text_matrix.Then(state.transformation);
    auto height = to_page.TransformVector(0, state.font_size * state.font->GetHeight());

    TextGlyph result;
    result.text = glyph.text;
    result.font_name = state.font->GetName();
    result.font_size = std::hypot(height.x, height.y);

    if (IsVertical(state)) {
        PlaceVertically(state, to_page, distance, result);
    } else {
        PlaceHorizontally(state, to_page, distance, result);
    }

    if (!HasValidPosition(result) || !IsOnPage(result)) {
        return;
    }

    if (!HasSpaceFor(result)) {
        ReportExcessiveText();
        return;
    }

    m_text_length += result.text.size();
    m_output.glyphs.push_back(result);
}

bool TextRenderer::HasSpaceFor(const TextGlyph& glyph) const {
    return m_output.glyphs.size() < ExtractionLimits::MAXIMUM_GLYPH_COUNT
        && glyph.text.size() <= ExtractionLimits::MAXIMUM_TEXT_LENGTH - m_text_length;
}

void TextRenderer::ReportExcessiveText() {
    if (!m_has_excessive_text) {
        m_output.AddProblem("The page has too much text, the rest is left out");
        m_has_excessive_text = true;
    }
}

void TextRenderer::PlaceHorizontally(const GraphicsState& state, const Matrix& to_page, double distance,
    TextGlyph& result) {
    auto origin = to_page.TransformPoint(0, state.rise);
    auto advance = to_page.TransformVector(distance * state.horizontal_scaling, 0);
    auto direction = to_page.TransformVector(state.font_size * state.horizontal_scaling, 0);

    result.x = origin.x;
    result.y = origin.y;
    result.advance_x = advance.x;
    result.advance_y = advance.y;
    SetDirection(direction, result);
}

// Characters are centered on the line, so move to where the layout, which knows only
// baselines, places them the same way
void TextRenderer::PlaceVertically(const GraphicsState& state, const Matrix& to_page, double distance,
    TextGlyph& result) {
    auto origin = to_page.TransformPoint(VERTICAL_BASELINE * state.font_size, state.rise);
    auto advance = to_page.TransformVector(0, distance);
    auto direction = to_page.TransformVector(0, -state.font_size);

    result.x = origin.x;
    result.y = origin.y;
    result.advance_x = advance.x;
    result.advance_y = advance.y;
    SetDirection(direction, result);
}

// Without a length there is no direction, which HasValidPosition rejects
void TextRenderer::SetDirection(const Point& direction, TextGlyph& result) {
    auto length = std::hypot(direction.x, direction.y);
    result.direction_x = direction.x / length;
    result.direction_y = direction.y / length;
}

bool TextRenderer::HasValidPosition(const TextGlyph& glyph) {
    return std::isfinite(glyph.x) && std::isfinite(glyph.y)
        && std::isfinite(glyph.advance_x) && std::isfinite(glyph.advance_y)
        && std::isfinite(glyph.direction_x) && std::isfinite(glyph.direction_y)
        && std::isfinite(glyph.font_size);
}

bool TextRenderer::IsOnPage(const TextGlyph& glyph) const {
    auto margin = glyph.font_size;
    return glyph.x > -margin && glyph.x < m_output.width + margin
        && glyph.y > -margin && glyph.y < m_output.height + margin;
}

} // text
} // cli
} // vanillapdf
