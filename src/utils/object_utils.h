#ifndef _VANILLAPDF_CLI_OBJECT_UTILS_H
#define _VANILLAPDF_CLI_OBJECT_UTILS_H

#include "utils/handle_guard.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <optional>
#include <string>

namespace vanillapdf {
namespace cli {

/**
 * @brief Lenient access to PDF objects.
 *
 * Fonts and resources of real documents are often incomplete, so nothing here
 * throws: an entry that is missing, unreadable or of an unexpected type gives an
 * empty guard or no value.
 *
 * Indirect references are resolved in every method that returns an object.
 */
class ObjectUtils {
public:
    static ObjectGuard FindObject(DictionaryObjectHandle* dictionary, const std::string& key);
    static DictionaryObjectGuard FindDictionary(DictionaryObjectHandle* dictionary, const std::string& key);
    static ArrayObjectGuard FindArray(DictionaryObjectHandle* dictionary, const std::string& key);
    static std::optional<double> FindNumber(DictionaryObjectHandle* dictionary, const std::string& key);
    static std::optional<std::string> FindName(DictionaryObjectHandle* dictionary, const std::string& key);

    /**
     * @brief Finds an entry of a page, or else of the page tree nodes it inherits from.
     */
    static ObjectGuard FindInheritedObject(DictionaryObjectHandle* page, const std::string& key);

    static size_type GetArraySize(ArrayObjectHandle* array);
    static ObjectGuard GetArrayItem(ArrayObjectHandle* array, size_type index);
    static double GetArrayNumber(ArrayObjectHandle* array, size_type index, double default_value);

    /**
     * @brief Converts an object to a dictionary, or a stream to the dictionary it has.
     */
    static DictionaryObjectGuard ToDictionary(ObjectHandle* object);

    static ArrayObjectGuard ToArray(ObjectHandle* object);
    static std::optional<double> ToNumber(ObjectHandle* object);
    static std::optional<std::string> ToName(ObjectHandle* object);

    /**
     * @brief The decoded bytes of a string.
     */
    static std::optional<std::string> ToStringData(ObjectHandle* object);

    /**
     * @brief The data of a stream with its filters applied.
     */
    static std::optional<std::string> ToStreamData(ObjectHandle* object);

private:
    // A reference can lead to another one, but a longer chain is a loop
    static constexpr int MAXIMUM_REFERENCE_DEPTH = 8;

    static constexpr int MAXIMUM_PAGE_TREE_DEPTH = 64;

    static ObjectType GetType(ObjectHandle* object);

    // Follows indirect references to the object itself. Null is the same as missing.
    static ObjectGuard Resolve(ObjectGuard object);

    static std::optional<std::string> ToData(const BufferHandle* buffer);
};

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_OBJECT_UTILS_H */
