#include "signature/signature_field_finder.h"
#include "utils/error.h"
#include "utils/object_utils.h"

#include <algorithm>
#include <utility>

namespace vanillapdf {
namespace cli {
namespace signature {

std::vector<SignatureFieldGuard> SignatureFieldFinder::FindSignedFields(DocumentHandle* document) {
    m_pending.clear();
    m_visited.clear();

    auto root_fields = ReadRootFields(document);
    AddPending(std::move(root_fields), 0);

    std::vector<SignatureFieldGuard> result;
    while (!m_pending.empty()) {
        auto current = std::move(m_pending.back());
        m_pending.pop_back();

        if (!MarkVisited(current.dictionary)) {
            continue;
        }

        auto signed_field = ReadSignedField(current.dictionary);
        if (signed_field) {
            result.push_back(std::move(signed_field));
        }

        auto children = ReadChildren(current.dictionary);
        AddPending(std::move(children), current.depth + 1);
    }

    return result;
}

std::vector<DictionaryObjectGuard> SignatureFieldFinder::ReadRootFields(DocumentHandle* document) {
    std::vector<DictionaryObjectGuard> result;

    CatalogGuard catalog;
    THROW_IF_NOT_SUCCESS(Document_GetCatalog(document, catalog.out()), "Failed to get catalog");

    InteractiveFormGuard interactive_form;
    auto form_result = Catalog_GetAcroForm(catalog, interactive_form.out());
    if (IsMissing(form_result)) {
        return result;
    }

    THROW_IF_NOT_SUCCESS(form_result, "Failed to get interactive form");

    FieldCollectionGuard fields;
    THROW_IF_NOT_SUCCESS(InteractiveForm_GetFields(interactive_form, fields.out()), "Failed to get fields");

    size_type field_count = 0;
    THROW_IF_NOT_SUCCESS(FieldCollection_GetSize(fields, &field_count), "Failed to get field count");

    for (size_type i = 0; i < field_count; i++) {
        FieldGuard field;
        THROW_IF_NOT_SUCCESS(FieldCollection_At(fields, i, field.out()), "Failed to get field");

        DictionaryObjectGuard dictionary;
        THROW_IF_NOT_SUCCESS(Field_GetBaseObject(field, dictionary.out()), "Failed to get field dictionary");
        result.push_back(std::move(dictionary));
    }

    return result;
}

std::vector<DictionaryObjectGuard> SignatureFieldFinder::ReadChildren(DictionaryObjectHandle* dictionary) {
    std::vector<DictionaryObjectGuard> result;

    auto children = ObjectUtils::FindArray(dictionary, "Kids");
    auto child_count = ObjectUtils::GetArraySize(children);
    for (size_type i = 0; i < child_count; i++) {
        auto child = ObjectUtils::GetArrayItem(children, i);
        auto child_dictionary = ObjectUtils::ToDictionary(child);
        if (child_dictionary) {
            result.push_back(std::move(child_dictionary));
        }
    }

    return result;
}

SignatureFieldGuard SignatureFieldFinder::ReadSignedField(DictionaryObjectHandle* dictionary) {
    // A value that is inherited belongs to the parent, which is visited as well
    auto value = ObjectUtils::FindObject(dictionary, "V");
    if (!value) {
        return SignatureFieldGuard();
    }

    FieldGuard field;
    THROW_IF_NOT_SUCCESS(Field_CreateFromDictionary(dictionary, field.out()), "Failed to read field");

    FieldType field_type = FieldType_Undefined;
    THROW_IF_NOT_SUCCESS(Field_GetType(field, &field_type), "Failed to get field type");
    if (field_type != FieldType_Signature) {
        return SignatureFieldGuard();
    }

    SignatureFieldGuard signature_field;
    THROW_IF_NOT_SUCCESS(SignatureField_FromField(field, signature_field.out()),
        "Failed to convert to signature field");
    return signature_field;
}

bool SignatureFieldFinder::IsMissing(error_type result) {
    return result == VANILLAPDF_ERROR_OBJECT_MISSING || result == VANILLAPDF_ERROR_OPTIONAL_ENTRY_MISSING;
}

void SignatureFieldFinder::AddPending(std::vector<DictionaryObjectGuard> dictionaries, int depth) {
    if (dictionaries.empty()) {
        return;
    }

    // Leaving them out could hide a signature
    if (depth > MAXIMUM_FIELD_DEPTH) {
        throw PdfException(VANILLAPDF_ERROR_PARAMETER_VALUE, "The form fields are nested too deeply");
    }

    // The last one is visited first
    std::reverse(dictionaries.begin(), dictionaries.end());
    for (auto& dictionary : dictionaries) {
        PendingField pending;
        pending.dictionary = std::move(dictionary);
        pending.depth = depth;
        m_pending.push_back(std::move(pending));
    }
}

bool SignatureFieldFinder::MarkVisited(DictionaryObjectHandle* dictionary) {
    ObjectGuard object;
    THROW_IF_NOT_SUCCESS(DictionaryObject_ToObject(dictionary, object.out()), "Failed to read field");

    // Only an object with a number can be referenced, and so be found again
    boolean_type is_indirect = VANILLAPDF_RV_FALSE;
    THROW_IF_NOT_SUCCESS(Object_IsIndirect(object, &is_indirect), "Failed to read field");
    if (is_indirect != VANILLAPDF_RV_TRUE) {
        return true;
    }

    biguint_type object_number = 0;
    THROW_IF_NOT_SUCCESS(Object_GetObjectNumber(object, &object_number), "Failed to get object number");

    auto inserted = m_visited.insert(object_number);
    return inserted.second;
}

} // signature
} // cli
} // vanillapdf
