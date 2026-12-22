#ifndef _VANILLAPDF_CLI_CONTENT_INTERPRETER_H
#define _VANILLAPDF_CLI_CONTENT_INTERPRETER_H

#include "text/content/content_resources.h"
#include "text/content/font_cache.h"
#include "text/content/graphics_state.h"
#include "text/content/operation_operands.h"
#include "text/content/page_text.h"
#include "text/content/text_renderer.h"
#include "utils/handle_guard.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <cstddef>
#include <string>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Interprets the content of a page, including the forms it draws.
 */
class ContentInterpreter {
public:
    ContentInterpreter(FileHandle* file, FontCache& font_cache, PageText& output);

    /**
     * @brief Interprets a content stream with the resources it uses.
     *
     * Throws PdfException when the content cannot be parsed.
     */
    void Run(const std::string& content, DictionaryObjectHandle* resources, const Matrix& transformation);

private:
    static constexpr std::size_t MAXIMUM_FORM_DEPTH = 32;

    // Forms that draw each other many times would take forever, even though each of
    // them is small
    static constexpr std::size_t MAXIMUM_FORM_COUNT = 50000;
    static constexpr std::size_t MAXIMUM_FORM_CONTENT_SIZE = 64 * 1024 * 1024;

    // Real content saves a few dozen states at most
    static constexpr std::size_t MAXIMUM_STATE_DEPTH = 10000;

    // Walking through the parsed content
    ContentInstructionCollectionGuard Parse(const std::string& content) const;
    void ProcessContent(const std::string& content, ContentResources& resources);
    void ProcessInstruction(ContentInstructionHandle* instruction);
    void ProcessTextObject(ContentObjectHandle* object);
    void ProcessOperation(ContentOperationHandle* operation);
    void ProcessGenericOperation(ContentOperationHandle* operation);

    // Each handles one group of operators and ignores all others
    void ProcessGraphicsOperator(ContentOperatorType type, const OperationOperands& operands);
    void ProcessTextStateOperator(ContentOperatorType type, const OperationOperands& operands);
    void ProcessTextPositionOperator(ContentOperatorType type, const OperationOperands& operands);

    void SaveState();
    void RestoreState();
    void ApplyGraphicsState(const std::string& name);
    void SelectFont(ContentOperationHandle* operation);

    void MoveToNextLine();
    void ShowText(ContentOperationHandle* operation);
    void ShowTextArray(ContentOperationHandle* operation);

    void DrawExternalObject(const std::string& name);
    void DrawForm(const std::string& name, ObjectHandle* form);
    bool CanDrawForm(ObjectHandle* form) const;

    // Count towards the limits of the page, and return false when they are used up
    bool CountForm();
    bool CountFormContent(std::size_t size);
    void ReportExcessiveForms();
    static Matrix ReadFormMatrix(DictionaryObjectHandle* form);

    FileHandle* m_file = nullptr;
    FontCache& m_font_cache;
    PageText& m_output;
    TextRenderer m_renderer;

    // The resources of the content being interpreted
    ContentResources* m_resources = nullptr;

    // The forms being drawn, outermost first
    std::vector<const ObjectHandle*> m_forms;

    // All forms drawn so far, including repeated ones
    std::size_t m_form_count = 0;
    std::size_t m_form_content_size = 0;
    bool m_has_excessive_forms = false;

    GraphicsState m_state;
    std::vector<GraphicsState> m_saved_states;

    // The count of saved states that belong to the content drawing this one, which
    // an unbalanced Q must not remove
    std::size_t m_outer_state_count = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CONTENT_INTERPRETER_H */
