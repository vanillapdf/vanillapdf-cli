#ifndef _VANILLAPDF_CLI_SIGNATURE_FIELD_FINDER_H
#define _VANILLAPDF_CLI_SIGNATURE_FIELD_FINDER_H

#include "utils/handle_guard.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <set>
#include <vector>

namespace vanillapdf {
namespace cli {
namespace signature {

/**
 * @brief Finds the signed fields of a document, including those that are grouped below other fields.
 *
 * InteractiveForm_GetFieldTree is not used, although it replaces InteractiveForm_GetFields: it
 * leaves out fields that are not references, and crashes when they are nested very deeply.
 *
 * See also: https://github.com/vanillapdf/vanillapdf/issues/812
 */
class SignatureFieldFinder {
public:
    /**
     * @brief The signature fields that have a value, in document order.
     */
    std::vector<SignatureFieldGuard> FindSignedFields(DocumentHandle* document);

private:
    struct PendingField {
        DictionaryObjectGuard dictionary;
        int depth = 0;
    };

    // Real documents only have a few levels
    static constexpr int MAXIMUM_FIELD_DEPTH = 100;

    // The fields at the top, or none when the document has no form
    static std::vector<DictionaryObjectGuard> ReadRootFields(DocumentHandle* document);
    static std::vector<DictionaryObjectGuard> ReadChildren(DictionaryObjectHandle* dictionary);

    // Empty when it is another type of field, or not signed
    static SignatureFieldGuard ReadSignedField(DictionaryObjectHandle* dictionary);

    static bool IsMissing(error_type result);

    void AddPending(std::vector<DictionaryObjectGuard> dictionaries, int depth);

    // False when the field was there before, as the children of a field can lead back to it
    bool MarkVisited(DictionaryObjectHandle* dictionary);

    // The next field is at the end
    std::vector<PendingField> m_pending;
    std::set<biguint_type> m_visited;
};

} // signature
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_SIGNATURE_FIELD_FINDER_H */
