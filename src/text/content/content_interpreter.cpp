#include "text/content/content_interpreter.h"
#include "text/extraction_limits.h"
#include "utils/error.h"
#include "utils/object_utils.h"

#include <algorithm>

namespace vanillapdf {
namespace cli {
namespace text {

ContentInterpreter::ContentInterpreter(FileHandle* file, FontCache& font_cache, PageText& output)
    : m_file(file), m_font_cache(font_cache), m_output(output), m_renderer(output) {
}

void ContentInterpreter::Run(const std::string& content, DictionaryObjectHandle* resources,
    const Matrix& transformation) {
    ContentResources content_resources(resources, m_font_cache);
    m_state.transformation = transformation;
    ProcessContent(content, content_resources);
}

ContentInstructionCollectionGuard ContentInterpreter::Parse(const std::string& content) const {
    BufferGuard buffer;
    THROW_IF_NOT_SUCCESS(Buffer_CreateFromData(content.data(), content.size(), buffer.out()),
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

void ContentInterpreter::ProcessContent(const std::string& content, ContentResources& resources) {
    auto instructions = Parse(content);
    m_resources = &resources;

    size_type size = 0;
    THROW_IF_NOT_SUCCESS(ContentInstructionCollection_GetSize(instructions, &size), "Failed to get content size");

    for (size_type i = 0; i < size; i++) {
        ContentInstructionGuard instruction;
        THROW_IF_NOT_SUCCESS(ContentInstructionCollection_At(instructions, i, instruction.out()),
            "Failed to get content instruction");
        ProcessInstruction(instruction);
    }
}

void ContentInterpreter::ProcessInstruction(ContentInstructionHandle* instruction) {
    ContentInstructionType type = ContentInstructionType_Undefined;
    THROW_IF_NOT_SUCCESS(ContentInstruction_GetInstructionType(instruction, &type),
        "Failed to get instruction type");

    if (type == ContentInstructionType_Operation) {
        ContentOperationGuard operation;
        THROW_IF_NOT_SUCCESS(ContentOperation_FromInstruction(instruction, operation.out()),
            "Failed to get content operation");
        ProcessOperation(operation);
        return;
    }

    ContentObjectGuard object;
    THROW_IF_NOT_SUCCESS(ContentObject_FromInstruction(instruction, object.out()), "Failed to get content object");

    ContentObjectType object_type = ContentObjectType_Undefined;
    THROW_IF_NOT_SUCCESS(ContentObject_GetObjectType(object, &object_type), "Failed to get content object type");

    // The other kind of object is an inline image
    if (object_type == ContentObjectType_Text) {
        ProcessTextObject(object);
    }
}

// Everything between BT and ET
void ContentInterpreter::ProcessTextObject(ContentObjectHandle* object) {
    m_renderer.SetPosition(TextRenderer::Position());

    ContentObjectTextGuard text;
    THROW_IF_NOT_SUCCESS(ContentObjectText_FromContentObject(object, text.out()), "Failed to get text object");

    size_type size = 0;
    THROW_IF_NOT_SUCCESS(ContentObjectText_GetOperationsSize(text, &size), "Failed to get text object size");

    for (size_type i = 0; i < size; i++) {
        ContentOperationGuard operation;
        THROW_IF_NOT_SUCCESS(ContentObjectText_GetOperationAt(text, i, operation.out()),
            "Failed to get text operation");
        ProcessOperation(operation);
    }
}

// Showing text and selecting a font have operation types of their own, everything
// else is a generic operation
void ContentInterpreter::ProcessOperation(ContentOperationHandle* operation) {
    ContentOperationType type = ContentOperationType_Undefined;
    THROW_IF_NOT_SUCCESS(ContentOperation_GetOperationType(operation, &type), "Failed to get operation type");

    switch (type) {
        case ContentOperationType_TextFont:
            SelectFont(operation);
            break;
        case ContentOperationType_TextShow:
            ShowText(operation);
            break;
        case ContentOperationType_TextShowArray:
            ShowTextArray(operation);
            break;
        case ContentOperationType_Generic:
            ProcessGenericOperation(operation);
            break;
        default:
            break;
    }
}

void ContentInterpreter::ProcessGenericOperation(ContentOperationHandle* operation) {
    ContentOperationGenericGuard generic;
    THROW_IF_NOT_SUCCESS(ContentOperationGeneric_FromContentOperation(operation, generic.out()),
        "Failed to get operation");

    ContentOperatorGuard content_operator;
    THROW_IF_NOT_SUCCESS(ContentOperationGeneric_GetOperator(generic, content_operator.out()),
        "Failed to get operator");

    ContentOperatorType type = ContentOperatorType_Undefined;
    THROW_IF_NOT_SUCCESS(ContentOperator_GetOperatorType(content_operator, &type), "Failed to get operator type");

    OperationOperands operands(generic);
    ProcessGraphicsOperator(type, operands);
    ProcessTextStateOperator(type, operands);
    ProcessTextPositionOperator(type, operands);
}

void ContentInterpreter::ProcessGraphicsOperator(ContentOperatorType type, const OperationOperands& operands) {
    switch (type) {
        case ContentOperatorType_SaveGraphicsState:
            SaveState();
            break;
        case ContentOperatorType_RestoreGraphicsState:
            RestoreState();
            break;
        case ContentOperatorType_TransformationMatrix:
            if (operands.HasMatrix()) {
                auto matrix = operands.GetMatrix();
                m_state.transformation = matrix.Then(m_state.transformation);
            }

            break;
        case ContentOperatorType_GraphicsState: {
            auto name = operands.GetName(0);
            ApplyGraphicsState(name);
            break;
        }
        case ContentOperatorType_InvokeXObject: {
            auto name = operands.GetName(0);
            DrawExternalObject(name);
            break;
        }
        default:
            break;
    }
}

void ContentInterpreter::ProcessTextStateOperator(ContentOperatorType type, const OperationOperands& operands) {
    switch (type) {
        case ContentOperatorType_CharacterSpacing:
            m_state.character_spacing = operands.GetNumber(0);
            break;
        case ContentOperatorType_WordSpacing:
            m_state.word_spacing = operands.GetNumber(0);
            break;
        case ContentOperatorType_HorizontalScaling:
            m_state.horizontal_scaling = operands.GetNumber(0) / 100;
            break;
        case ContentOperatorType_Leading:
            m_state.leading = operands.GetNumber(0);
            break;
        case ContentOperatorType_TextRise:
            m_state.rise = operands.GetNumber(0);
            break;
        default:
            break;
    }
}

void ContentInterpreter::ProcessTextPositionOperator(ContentOperatorType type, const OperationOperands& operands) {
    switch (type) {
        case ContentOperatorType_TextTranslate:
            m_renderer.MoveLine(operands.GetNumber(0), operands.GetNumber(1));
            break;
        case ContentOperatorType_TextTranslateLeading:
            m_state.leading = -operands.GetNumber(1);
            m_renderer.MoveLine(operands.GetNumber(0), operands.GetNumber(1));
            break;
        case ContentOperatorType_TextMatrix:
            if (operands.HasMatrix()) {
                auto matrix = operands.GetMatrix();
                m_renderer.SetLineMatrix(matrix);
            }

            break;
        case ContentOperatorType_TextNextLine:
            MoveToNextLine();
            break;
        case ContentOperatorType_TextNextLineShow: {
            auto data = operands.GetStringData(0);
            MoveToNextLine();
            m_renderer.ShowString(m_state, data);
            break;
        }
        case ContentOperatorType_TextNextLineShowSpacing: {
            auto data = operands.GetStringData(2);
            m_state.word_spacing = operands.GetNumber(0);
            m_state.character_spacing = operands.GetNumber(1);
            MoveToNextLine();
            m_renderer.ShowString(m_state, data);
            break;
        }
        default:
            break;
    }
}

void ContentInterpreter::SaveState() {
    if (m_saved_states.size() < ExtractionLimits::MAXIMUM_STATE_DEPTH) {
        m_saved_states.push_back(m_state);
    }
}

void ContentInterpreter::RestoreState() {
    if (m_saved_states.size() > m_outer_state_count) {
        m_state = m_saved_states.back();
        m_saved_states.pop_back();
    }
}

// An extended graphics state can select a font as well
void ContentInterpreter::ApplyGraphicsState(const std::string& name) {
    auto* state = m_resources->FindGraphicsState(name);
    auto font = ObjectUtils::FindArray(state, "Font");
    if (ObjectUtils::GetArraySize(font) != 2) {
        return;
    }

    auto font_object = ObjectUtils::GetArrayItem(font, 0);
    m_state.font = m_font_cache.Load(font_object);
    m_state.font_size = ObjectUtils::GetArrayNumber(font, 1, 0);
}

void ContentInterpreter::SelectFont(ContentOperationHandle* operation) {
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

    auto font_name = ObjectUtils::ToName(name_object).value_or("");
    m_state.font = m_resources->FindFont(font_name);
    m_state.font_size = static_cast<double>(size);
}

void ContentInterpreter::MoveToNextLine() {
    m_renderer.MoveLine(0, -m_state.leading);
}

void ContentInterpreter::ShowText(ContentOperationHandle* operation) {
    ContentOperationTextShowGuard text_show;
    THROW_IF_NOT_SUCCESS(ContentOperationTextShow_FromContentOperation(operation, text_show.out()),
        "Failed to get text operation");

    StringObjectGuard text;
    THROW_IF_NOT_SUCCESS(ContentOperationTextShow_GetValue(text_show, text.out()), "Failed to get shown text");

    ObjectGuard text_object;
    THROW_IF_NOT_SUCCESS(StringObject_ToObject(text, text_object.out()), "Failed to convert shown text");

    auto data = ObjectUtils::ToStringData(text_object).value_or("");
    m_renderer.ShowString(m_state, data);
}

// Strings, with numbers between them that adjust the position
void ContentInterpreter::ShowTextArray(ContentOperationHandle* operation) {
    ContentOperationTextShowArrayGuard text_show;
    THROW_IF_NOT_SUCCESS(ContentOperationTextShowArray_FromContentOperation(operation, text_show.out()),
        "Failed to get text operation");

    ArrayObjectGuard items;
    THROW_IF_NOT_SUCCESS(ContentOperationTextShowArray_GetValue(text_show, items.out()), "Failed to get shown text");

    auto size = ObjectUtils::GetArraySize(items);
    for (size_type i = 0; i < size; i++) {
        auto item = ObjectUtils::GetArrayItem(items, i);
        auto data = ObjectUtils::ToStringData(item);
        if (data.has_value()) {
            m_renderer.ShowString(m_state, data.value());
        } else {
            auto adjustment = ObjectUtils::ToNumber(item).value_or(0);
            m_renderer.MoveBack(m_state, adjustment);
        }
    }
}

// Images are the other kind of external object and have no text
void ContentInterpreter::DrawExternalObject(const std::string& name) {
    auto* object = m_resources->FindExternalObject(name);
    auto dictionary = ObjectUtils::ToDictionary(object);
    auto subtype = ObjectUtils::FindName(dictionary, "Subtype").value_or("");
    if (subtype == "Form" && CanDrawForm(object)) {
        DrawForm(name, object);
    }
}

// A form that draws itself would never end
bool ContentInterpreter::CanDrawForm(ObjectHandle* form) const {
    bool is_being_drawn = std::find(m_forms.begin(), m_forms.end(), form) != m_forms.end();
    return !is_being_drawn && !m_has_excessive_forms && m_forms.size() < ExtractionLimits::MAXIMUM_FORM_DEPTH;
}

bool ContentInterpreter::CountForm() {
    if (m_form_count >= ExtractionLimits::MAXIMUM_FORM_COUNT) {
        ReportExcessiveForms();
        return false;
    }

    m_form_count += 1;
    return true;
}

bool ContentInterpreter::CountFormContent(std::size_t size) {
    if (size > ExtractionLimits::MAXIMUM_FORM_CONTENT_SIZE - m_form_content_size) {
        ReportExcessiveForms();
        return false;
    }

    m_form_content_size += size;
    return true;
}

void ContentInterpreter::ReportExcessiveForms() {
    m_output.AddProblem("The page draws too many forms, the rest is left out");
    m_has_excessive_forms = true;
}

void ContentInterpreter::DrawForm(const std::string& name, ObjectHandle* form) {
    // Counted before reading it, as forms that cannot be read take time as well
    if (!CountForm()) {
        return;
    }

    auto content = ObjectUtils::ToStreamData(form);
    if (!content.has_value()) {
        m_output.AddProblem("Failed to read form " + name);
        return;
    }

    if (!CountFormContent(content->size())) {
        return;
    }

    // Without resources of its own, a form uses those of the page
    auto dictionary = ObjectUtils::ToDictionary(form);
    auto own_resources = ObjectUtils::FindDictionary(dictionary, "Resources");
    auto* form_resources = own_resources ? own_resources.get() : m_resources->GetDictionary();
    ContentResources resources(form_resources, m_font_cache);

    auto outer_state = m_state;
    auto outer_position = m_renderer.GetPosition();
    auto* outer_resources = m_resources;
    auto outer_state_count = m_outer_state_count;
    auto saved_state_count = m_saved_states.size();

    auto matrix = ReadFormMatrix(dictionary);
    m_state.transformation = matrix.Then(m_state.transformation);
    m_outer_state_count = saved_state_count;
    m_forms.push_back(form);

    // The rest of the page is still worth having when a form is broken
    try {
        ProcessContent(content.value(), resources);
    } catch (const PdfException& ex) {
        m_output.AddProblem("Failed to read form " + name + ": " + ex.what());
    }

    m_forms.pop_back();
    m_saved_states.resize(saved_state_count);
    m_outer_state_count = outer_state_count;
    m_resources = outer_resources;
    m_renderer.SetPosition(outer_position);
    m_state = outer_state;
}

Matrix ContentInterpreter::ReadFormMatrix(DictionaryObjectHandle* form) {
    auto array = ObjectUtils::FindArray(form, "Matrix");
    if (ObjectUtils::GetArraySize(array) != 6) {
        return Matrix();
    }

    auto a = ObjectUtils::GetArrayNumber(array, 0, 1);
    auto b = ObjectUtils::GetArrayNumber(array, 1, 0);
    auto c = ObjectUtils::GetArrayNumber(array, 2, 0);
    auto d = ObjectUtils::GetArrayNumber(array, 3, 1);
    auto e = ObjectUtils::GetArrayNumber(array, 4, 0);
    auto f = ObjectUtils::GetArrayNumber(array, 5, 0);
    return Matrix(a, b, c, d, e, f);
}

} // text
} // cli
} // vanillapdf
