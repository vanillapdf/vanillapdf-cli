#include "text/content_interpreter.h"
#include "text/pdf_object.h"
#include "utils/error.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string_view>
#include <utility>

namespace vanillapdf {
namespace cli {

namespace {

const std::size_t MAXIMUM_FORM_DEPTH = 32;

// Real content saves a few dozen states at most
const std::size_t MAXIMUM_STATE_DEPTH = 10000;

// Relative to the font size, see add_glyph
const double VERTICAL_BASELINE = -0.3;

const double DEFAULT_PAGE_WIDTH = 612;
const double DEFAULT_PAGE_HEIGHT = 792;

struct Point {
    double x = 0;
    double y = 0;
};

// The transformation [a b c d e f] of ISO 32000 8.3.3
struct Matrix {
    double a = 1;
    double b = 0;
    double c = 0;
    double d = 1;
    double e = 0;
    double f = 0;
};

// Apply first, then second
Matrix multiply(const Matrix& first, const Matrix& second) {
    Matrix result;
    result.a = first.a * second.a + first.b * second.c;
    result.b = first.a * second.b + first.b * second.d;
    result.c = first.c * second.a + first.d * second.c;
    result.d = first.c * second.b + first.d * second.d;
    result.e = first.e * second.a + first.f * second.c + second.e;
    result.f = first.e * second.b + first.f * second.d + second.f;
    return result;
}

Matrix translation(double x, double y) {
    Matrix result;
    result.e = x;
    result.f = y;
    return result;
}

Point transform_point(const Matrix& matrix, double x, double y) {
    Point result;
    result.x = x * matrix.a + y * matrix.c + matrix.e;
    result.y = x * matrix.b + y * matrix.d + matrix.f;
    return result;
}

// Transform a distance, which translation does not affect
Point transform_vector(const Matrix& matrix, double x, double y) {
    Point result;
    result.x = x * matrix.a + y * matrix.c;
    result.y = x * matrix.b + y * matrix.d;
    return result;
}

Matrix to_matrix(ArrayObjectHandle* array) {
    Matrix result;
    if (get_array_size(array) != 6) {
        return result;
    }

    result.a = get_array_number(array, 0, 1);
    result.b = get_array_number(array, 1, 0);
    result.c = get_array_number(array, 2, 0);
    result.d = get_array_number(array, 3, 1);
    result.e = get_array_number(array, 4, 0);
    result.f = get_array_number(array, 5, 0);
    return result;
}

// The part of the graphics state that matters for text
struct GraphicsState {
    Matrix transformation;
    std::shared_ptr<const TextFont> font;
    double font_size = 0;
    double character_spacing = 0;
    double word_spacing = 0;
    double horizontal_scaling = 1;
    double leading = 0;
    double rise = 0;
};

// The operands of an operation, read on demand. Does not own the operation.
class Operands {
public:
    explicit Operands(ContentOperationGenericHandle* operation) : m_operation(operation) {
        THROW_IF_NOT_SUCCESS(ContentOperationGeneric_GetOperandsSize(operation, &m_size),
            "Failed to get operand count");
    }

    size_type size() const {
        return m_size;
    }

    ObjectGuard object(size_type index) const {
        ObjectGuard result;
        if (index >= m_size
            || ContentOperationGeneric_GetOperandAt(m_operation, index, result.out()) != VANILLAPDF_ERROR_SUCCESS) {
            return ObjectGuard();
        }

        return result;
    }

    double number(size_type index) const {
        auto operand = object(index);
        return to_number(operand).value_or(0);
    }

    std::string name(size_type index) const {
        auto operand = object(index);
        return to_name(operand).value_or("");
    }

    std::string string_data(size_type index) const {
        auto operand = object(index);
        return to_string_data(operand).value_or("");
    }

    Matrix matrix() const {
        Matrix result;
        result.a = number(0);
        result.b = number(1);
        result.c = number(2);
        result.d = number(3);
        result.e = number(4);
        result.f = number(5);
        return result;
    }

private:
    ContentOperationGenericHandle* m_operation = nullptr;
    size_type m_size = 0;
};

class ContentInterpreter {
public:
    ContentInterpreter(FileHandle* file, FontCache& fonts, PageText& output)
        : m_file(file), m_fonts(fonts), m_output(output) {
    }

    // Interpret a content stream with the resources it uses
    void run(const std::string& content, DictionaryObjectHandle* resources) {
        auto instructions = parse(content);

        // The font names are only meaningful for these resources
        auto outer_resources = m_resources;
        auto outer_fonts = m_named_fonts;
        m_resources = resources;
        m_named_fonts.clear();

        // An unbalanced Q must not remove the states of the content drawing this one
        auto outer_base = m_state_base;
        m_state_base = m_states.size();

        size_type size = 0;
        THROW_IF_NOT_SUCCESS(ContentInstructionCollection_GetSize(instructions, &size),
            "Failed to get content size");

        for (size_type i = 0; i < size; i++) {
            ContentInstructionGuard instruction;
            THROW_IF_NOT_SUCCESS(ContentInstructionCollection_At(instructions, i, instruction.out()),
                "Failed to get content instruction");
            process_instruction(instruction);
        }

        m_states.resize(m_state_base);
        m_state_base = outer_base;
        m_named_fonts = outer_fonts;
        m_resources = outer_resources;
    }

    void set_transformation(const Matrix& transformation) {
        m_state.transformation = transformation;
    }

private:
    ContentInstructionCollectionGuard parse(const std::string& content) {
        // The C API takes a mutable pointer, but copies the data
        auto* data = const_cast<char*>(content.data());

        BufferGuard buffer;
        THROW_IF_NOT_SUCCESS(Buffer_CreateFromData(data, content.size(), buffer.out()),
            "Failed to create content buffer");

        InputStreamGuard stream;
        THROW_IF_NOT_SUCCESS(Buffer_ToInputStream(buffer, stream.out()), "Failed to read content");

        ContentParserGuard parser;
        THROW_IF_NOT_SUCCESS(ContentParser_Create(m_file, stream, parser.out()), "Failed to create content parser");

        ContentInstructionCollectionGuard instructions;
        THROW_IF_NOT_SUCCESS(ContentParser_ReadInstructionCollection(parser, instructions.out()),
            "Failed to parse content");

        return instructions;
    }

    void process_instruction(ContentInstructionHandle* instruction) {
        ContentInstructionType type = ContentInstructionType_Undefined;
        THROW_IF_NOT_SUCCESS(ContentInstruction_GetInstructionType(instruction, &type),
            "Failed to get instruction type");

        if (type == ContentInstructionType_Operation) {
            ContentOperationGuard operation;
            THROW_IF_NOT_SUCCESS(ContentOperation_FromInstruction(instruction, operation.out()),
                "Failed to get content operation");
            process_operation(operation);
            return;
        }

        ContentObjectGuard object;
        THROW_IF_NOT_SUCCESS(ContentObject_FromInstruction(instruction, object.out()),
            "Failed to get content object");

        ContentObjectType object_type = ContentObjectType_Undefined;
        THROW_IF_NOT_SUCCESS(ContentObject_GetObjectType(object, &object_type), "Failed to get content object type");

        // The other kind of object is an inline image
        if (object_type == ContentObjectType_Text) {
            process_text_object(object);
        }
    }

    // Everything between BT and ET
    void process_text_object(ContentObjectHandle* object) {
        m_text_matrix = Matrix();
        m_line_matrix = Matrix();

        ContentObjectTextGuard text;
        THROW_IF_NOT_SUCCESS(ContentObjectText_FromContentObject(object, text.out()), "Failed to get text object");

        size_type size = 0;
        THROW_IF_NOT_SUCCESS(ContentObjectText_GetOperationsSize(text, &size), "Failed to get text object size");

        for (size_type i = 0; i < size; i++) {
            ContentOperationGuard operation;
            THROW_IF_NOT_SUCCESS(ContentObjectText_GetOperationAt(text, i, operation.out()),
                "Failed to get text operation");
            process_operation(operation);
        }
    }

    // Showing text and selecting a font have operation types of their own, everything
    // else is a generic operation
    void process_operation(ContentOperationHandle* operation) {
        ContentOperationType type = ContentOperationType_Undefined;
        THROW_IF_NOT_SUCCESS(ContentOperation_GetOperationType(operation, &type), "Failed to get operation type");

        switch (type) {
            case ContentOperationType_TextFont:
                set_font(operation);
                break;
            case ContentOperationType_TextShow:
                show_text(operation);
                break;
            case ContentOperationType_TextShowArray:
                show_text_array(operation);
                break;
            case ContentOperationType_Generic:
                process_generic_operation(operation);
                break;
            default:
                break;
        }
    }

    void process_generic_operation(ContentOperationHandle* operation) {
        ContentOperationGenericGuard generic;
        THROW_IF_NOT_SUCCESS(ContentOperationGeneric_FromContentOperation(operation, generic.out()),
            "Failed to get operation");

        ContentOperatorGuard content_operator;
        THROW_IF_NOT_SUCCESS(ContentOperationGeneric_GetOperator(generic, content_operator.out()),
            "Failed to get operator");

        ContentOperatorType type = ContentOperatorType_Undefined;
        THROW_IF_NOT_SUCCESS(ContentOperator_GetOperatorType(content_operator, &type),
            "Failed to get operator type");

        Operands operands(generic);
        switch (type) {
            case ContentOperatorType_SaveGraphicsState:
                if (m_states.size() < MAXIMUM_STATE_DEPTH) {
                    m_states.push_back(m_state);
                }

                break;
            case ContentOperatorType_RestoreGraphicsState:
                if (m_states.size() > m_state_base) {
                    m_state = m_states.back();
                    m_states.pop_back();
                }

                break;
            case ContentOperatorType_TransformationMatrix:
                if (operands.size() == 6) {
                    auto matrix = operands.matrix();
                    m_state.transformation = multiply(matrix, m_state.transformation);
                }

                break;
            case ContentOperatorType_GraphicsState: {
                auto name = operands.name(0);
                apply_graphics_state(name);
                break;
            }
            case ContentOperatorType_InvokeXObject: {
                auto name = operands.name(0);
                draw_object(name);
                break;
            }
            case ContentOperatorType_CharacterSpacing:
                m_state.character_spacing = operands.number(0);
                break;
            case ContentOperatorType_WordSpacing:
                m_state.word_spacing = operands.number(0);
                break;
            case ContentOperatorType_HorizontalScaling:
                m_state.horizontal_scaling = operands.number(0) / 100;
                break;
            case ContentOperatorType_Leading:
                m_state.leading = operands.number(0);
                break;
            case ContentOperatorType_TextRise:
                m_state.rise = operands.number(0);
                break;
            case ContentOperatorType_TextTranslateLeading:
                m_state.leading = -operands.number(1);
                move_line(operands.number(0), -m_state.leading);
                break;
            case ContentOperatorType_TextTranslate: {
                auto x = operands.number(0);
                auto y = operands.number(1);
                move_line(x, y);
                break;
            }
            case ContentOperatorType_TextMatrix:
                if (operands.size() == 6) {
                    m_line_matrix = operands.matrix();
                    m_text_matrix = m_line_matrix;
                }

                break;
            case ContentOperatorType_TextNextLine:
                move_line(0, -m_state.leading);
                break;
            case ContentOperatorType_TextNextLineShow: {
                auto data = operands.string_data(0);
                move_line(0, -m_state.leading);
                show_string(data);
                break;
            }
            case ContentOperatorType_TextNextLineShowSpacing: {
                auto data = operands.string_data(2);
                m_state.word_spacing = operands.number(0);
                m_state.character_spacing = operands.number(1);
                move_line(0, -m_state.leading);
                show_string(data);
                break;
            }
            default:
                break;
        }
    }

    void move_line(double x, double y) {
        m_line_matrix = multiply(translation(x, y), m_line_matrix);
        m_text_matrix = m_line_matrix;
    }

    void set_font(ContentOperationHandle* operation) {
        ContentOperationTextFontGuard text_font;
        THROW_IF_NOT_SUCCESS(ContentOperationTextFont_FromContentOperation(operation, text_font.out()),
            "Failed to get font operation");

        NameObjectGuard name;
        THROW_IF_NOT_SUCCESS(ContentOperationTextFont_GetName(text_font, name.out()), "Failed to get font name");

        RealObjectGuard scale;
        THROW_IF_NOT_SUCCESS(ContentOperationTextFont_GetScale(text_font, scale.out()), "Failed to get font size");

        real_type size = 0;
        THROW_IF_NOT_SUCCESS(RealObject_GetValue(scale, &size), "Failed to read font size");

        ObjectGuard name_object;
        THROW_IF_NOT_SUCCESS(NameObject_ToObject(name, name_object.out()), "Failed to convert font name");

        auto font_name = to_name(name_object).value_or("");
        m_state.font = find_font(font_name);
        m_state.font_size = static_cast<double>(size);
    }

    std::shared_ptr<const TextFont> find_font(const std::string& name) {
        auto named = m_named_fonts.find(name);
        if (named != m_named_fonts.end()) {
            return named->second;
        }

        auto font_resources = find_dictionary(m_resources, "Font");
        auto font_object = find_object(font_resources, name);
        auto font = m_fonts.load(font_object);
        m_named_fonts[name] = font;
        return font;
    }

    // An extended graphics state can select a font as well
    void apply_graphics_state(const std::string& name) {
        auto states = find_dictionary(m_resources, "ExtGState");
        auto state = find_dictionary(states, name);
        auto font = find_array(state, "Font");
        if (get_array_size(font) == 2) {
            auto font_object = get_array_item(font, 0);
            m_state.font = m_fonts.load(font_object);
            m_state.font_size = get_array_number(font, 1, 0);
        }
    }

    // Images are the other kind of external object and have no text
    void draw_object(const std::string& name) {
        auto objects = find_dictionary(m_resources, "XObject");
        auto object = find_object(objects, name);
        auto dictionary = to_dictionary(object);
        auto subtype = find_name(dictionary, "Subtype").value_or("");
        if (subtype != "Form") {
            return;
        }

        const ObjectHandle* identity = object;
        bool is_drawing_itself = std::find(m_forms.begin(), m_forms.end(), identity) != m_forms.end();
        if (is_drawing_itself || m_forms.size() >= MAXIMUM_FORM_DEPTH) {
            return;
        }

        auto content = to_stream_data(object);
        if (!content.has_value()) {
            m_output.problems.push_back("Failed to read form " + name);
            return;
        }

        // Without resources of its own, a form uses those of the page
        auto resources = find_dictionary(dictionary, "Resources");
        DictionaryObjectHandle* form_resources = m_resources;
        if (resources) {
            form_resources = resources;
        }

        auto outer_state = m_state;
        auto outer_text_matrix = m_text_matrix;
        auto outer_line_matrix = m_line_matrix;

        auto matrix_array = find_array(dictionary, "Matrix");
        auto matrix = to_matrix(matrix_array);
        m_state.transformation = multiply(matrix, m_state.transformation);
        m_forms.push_back(identity);

        // The rest of the page is still worth having when a form is broken. Only
        // parsing can fail, which happens before run changes any member.
        try {
            run(content.value(), form_resources);
        } catch (const PdfException& ex) {
            m_output.problems.push_back("Failed to read form " + name + ": " + ex.what());
        }

        m_forms.pop_back();
        m_line_matrix = outer_line_matrix;
        m_text_matrix = outer_text_matrix;
        m_state = outer_state;
    }

    void show_text(ContentOperationHandle* operation) {
        ContentOperationTextShowGuard text_show;
        THROW_IF_NOT_SUCCESS(ContentOperationTextShow_FromContentOperation(operation, text_show.out()),
            "Failed to get text operation");

        StringObjectGuard text;
        THROW_IF_NOT_SUCCESS(ContentOperationTextShow_GetValue(text_show, text.out()), "Failed to get shown text");

        ObjectGuard text_object;
        THROW_IF_NOT_SUCCESS(StringObject_ToObject(text, text_object.out()), "Failed to convert shown text");

        auto data = to_string_data(text_object);
        show_string(data.value_or(""));
    }

    void show_text_array(ContentOperationHandle* operation) {
        ContentOperationTextShowArrayGuard text_show;
        THROW_IF_NOT_SUCCESS(ContentOperationTextShowArray_FromContentOperation(operation, text_show.out()),
            "Failed to get text operation");

        ArrayObjectGuard items;
        THROW_IF_NOT_SUCCESS(ContentOperationTextShowArray_GetValue(text_show, items.out()),
            "Failed to get shown text");

        auto size = get_array_size(items);
        for (size_type i = 0; i < size; i++) {
            auto item = get_array_item(items, i);
            auto data = to_string_data(item);
            if (data.has_value()) {
                show_string(data.value());
                continue;
            }

            // A number moves back by thousandths of the font size
            auto adjustment = to_number(item).value_or(0);
            advance(-adjustment / 1000 * m_state.font_size);
        }
    }

    // Move the text position by a distance along the writing direction
    void advance(double distance) {
        if (m_state.font != nullptr && m_state.font->is_vertical()) {
            m_text_matrix = multiply(translation(0, distance), m_text_matrix);
        } else {
            m_text_matrix = multiply(translation(distance * m_state.horizontal_scaling, 0), m_text_matrix);
        }
    }

    void show_string(const std::string& data) {
        if (m_state.font == nullptr) {
            return;
        }

        auto font_name = m_state.font->name();
        auto& statistics = m_output.fonts[*font_name];
        auto glyphs = m_state.font->decode(data);

        for (const auto& glyph : glyphs) {
            statistics.total += 1;
            if (glyph.is_unmapped) {
                statistics.count += 1;
            }

            auto distance = glyph.advance * m_state.font_size + m_state.character_spacing;
            if (glyph.is_word_space) {
                distance += m_state.word_spacing;
            }

            add_glyph(glyph, distance, font_name);
            advance(distance);
        }
    }

    void add_glyph(const FontGlyph& glyph, double distance, const std::shared_ptr<const std::string>& font_name) {
        auto to_page = multiply(m_text_matrix, m_state.transformation);

        TextGlyph result;
        result.text = glyph.text;
        result.font_name = font_name;

        auto origin = transform_point(to_page, 0, m_state.rise);
        auto advance_vector = transform_vector(to_page, distance * m_state.horizontal_scaling, 0);
        auto direction = transform_vector(to_page, m_state.font_size * m_state.horizontal_scaling, 0);
        if (m_state.font->is_vertical()) {
            // Characters are centered on the line, so move to where the layout, which
            // knows only baselines, places them the same way
            origin = transform_point(to_page, VERTICAL_BASELINE * m_state.font_size, m_state.rise);
            advance_vector = transform_vector(to_page, 0, distance);
            direction = transform_vector(to_page, 0, -m_state.font_size);
        }

        result.x = origin.x;
        result.y = origin.y;
        result.advance_x = advance_vector.x;
        result.advance_y = advance_vector.y;

        auto direction_length = std::hypot(direction.x, direction.y);
        auto height = transform_vector(to_page, 0, m_state.font_size * m_state.font->height());
        result.font_size = std::hypot(height.x, height.y);

        // Text scaled to nothing, or with coordinates that are not numbers
        if (!(direction_length > 0) || !std::isfinite(origin.x) || !std::isfinite(origin.y)
            || !std::isfinite(advance_vector.x) || !std::isfinite(advance_vector.y)
            || !std::isfinite(result.font_size)) {
            return;
        }

        result.direction_x = direction.x / direction_length;
        result.direction_y = direction.y / direction_length;

        if (is_on_page(result)) {
            m_output.glyphs.push_back(result);
        }
    }

    // Printer's marks and leftovers of cropped pages are not visible
    bool is_on_page(const TextGlyph& glyph) const {
        auto margin = glyph.font_size;
        return glyph.x > -margin && glyph.x < m_output.width + margin
            && glyph.y > -margin && glyph.y < m_output.height + margin;
    }

    FileHandle* m_file = nullptr;
    FontCache& m_fonts;
    PageText& m_output;

    DictionaryObjectHandle* m_resources = nullptr;
    std::map<std::string, std::shared_ptr<const TextFont>> m_named_fonts;

    // The forms being drawn, outermost first
    std::vector<const ObjectHandle*> m_forms;

    GraphicsState m_state;
    std::vector<GraphicsState> m_states;
    std::size_t m_state_base = 0;
    Matrix m_text_matrix;
    Matrix m_line_matrix;
};

struct Box {
    double left = 0;
    double bottom = 0;
    double right = 0;
    double top = 0;
};

std::optional<Box> find_page_box(DictionaryObjectHandle* page, const std::string& key) {
    auto object = find_inherited_object(page, key);
    auto array = to_array(object);
    if (get_array_size(array) != 4) {
        return std::nullopt;
    }

    // Any two opposite corners are allowed
    auto first_x = get_array_number(array, 0, 0);
    auto first_y = get_array_number(array, 1, 0);
    auto second_x = get_array_number(array, 2, 0);
    auto second_y = get_array_number(array, 3, 0);

    Box result;
    result.left = std::min(first_x, second_x);
    result.bottom = std::min(first_y, second_y);
    result.right = std::max(first_x, second_x);
    result.top = std::max(first_y, second_y);
    if (result.right <= result.left || result.top <= result.bottom) {
        return std::nullopt;
    }

    return result;
}

// The visible part of the page: the crop box within the media box
Box find_visible_box(DictionaryObjectHandle* page) {
    Box fallback;
    fallback.right = DEFAULT_PAGE_WIDTH;
    fallback.top = DEFAULT_PAGE_HEIGHT;

    auto media_box = find_page_box(page, "MediaBox").value_or(fallback);
    auto crop_box = find_page_box(page, "CropBox").value_or(media_box);

    Box result;
    result.left = std::max(media_box.left, crop_box.left);
    result.bottom = std::max(media_box.bottom, crop_box.bottom);
    result.right = std::min(media_box.right, crop_box.right);
    result.top = std::min(media_box.top, crop_box.top);
    if (result.right <= result.left || result.top <= result.bottom) {
        return media_box;
    }

    return result;
}

int find_rotation(DictionaryObjectHandle* page) {
    auto object = find_inherited_object(page, "Rotate");
    auto degrees = std::fmod(to_number(object).value_or(0), 360);
    auto quarter_turns = (static_cast<int>(degrees) / 90 + 4) % 4;
    return quarter_turns * 90;
}

// From default user space to the page as displayed, with the origin at the top left
Matrix page_transformation(const Box& box, int rotation) {
    Matrix result;
    switch (rotation) {
        case 90:
            result.a = 0;
            result.b = 1;
            result.c = 1;
            result.d = 0;
            result.e = -box.bottom;
            result.f = -box.left;
            break;
        case 180:
            result.a = -1;
            result.d = 1;
            result.e = box.right;
            result.f = -box.bottom;
            break;
        case 270:
            result.a = 0;
            result.b = -1;
            result.c = -1;
            result.d = 0;
            result.e = box.top;
            result.f = box.right;
            break;
        default:
            result.a = 1;
            result.d = -1;
            result.e = -box.left;
            result.f = box.top;
            break;
    }

    return result;
}

// The streams of a page form a single one, divided between tokens
std::string read_page_content(DictionaryObjectHandle* page, std::vector<std::string>& problems) {
    auto contents = find_object(page, "Contents");
    auto streams = to_array(contents);
    std::string result;

    if (!streams) {
        auto data = to_stream_data(contents);
        if (contents && !data.has_value()) {
            throw PdfException(VANILLAPDF_ERROR_GENERAL, "Failed to read page content");
        }

        return data.value_or("");
    }

    auto size = get_array_size(streams);
    for (size_type i = 0; i < size; i++) {
        auto stream = get_array_item(streams, i);
        auto data = to_stream_data(stream);
        if (!data.has_value()) {
            problems.push_back("Failed to read a content stream");
            continue;
        }

        result += data.value();
        result.push_back('\n');
    }

    return result;
}

} // namespace

std::shared_ptr<const TextFont> FontCache::load(ObjectHandle* font_object) {
    auto cached = m_entries.find(font_object);
    if (cached != m_entries.end()) {
        return cached->second.font;
    }

    auto dictionary = to_dictionary(font_object);
    auto font = std::make_shared<const TextFont>(dictionary);
    if (!dictionary) {
        // Not cached, as there is no object that could identify it
        return font;
    }

    // A second reference to the same object, which the entry owns
    ObjectGuard object;
    THROW_IF_NOT_SUCCESS(DictionaryObject_ToObject(dictionary, object.out()), "Failed to convert font");

    const ObjectHandle* identity = object;
    Entry entry;
    entry.object = std::move(object);
    entry.font = font;
    m_entries[identity] = std::move(entry);
    return font;
}

PageText extract_page_text(FileHandle* file, PageObjectHandle* page, FontCache& fonts) {
    DictionaryObjectGuard dictionary;
    THROW_IF_NOT_SUCCESS(PageObject_GetBaseObject(page, dictionary.out()), "Failed to get page dictionary");

    PageText result;
    auto box = find_visible_box(dictionary);
    result.rotation = find_rotation(dictionary);
    result.width = box.right - box.left;
    result.height = box.top - box.bottom;
    if (result.rotation == 90 || result.rotation == 270) {
        std::swap(result.width, result.height);
    }

    auto content = read_page_content(dictionary, result.problems);
    auto resources_object = find_inherited_object(dictionary, "Resources");
    auto resources = to_dictionary(resources_object);
    auto transformation = page_transformation(box, result.rotation);

    ContentInterpreter interpreter(file, fonts, result);
    interpreter.set_transformation(transformation);
    interpreter.run(content, resources);
    return result;
}

} // cli
} // vanillapdf
