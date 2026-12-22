#ifndef _VANILLAPDF_CLI_PDF_OBJECT_H
#define _VANILLAPDF_CLI_PDF_OBJECT_H

#include "utils/handle_guard.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <optional>
#include <string>

namespace vanillapdf {
namespace cli {

// Lenient access to PDF objects. Fonts and resources of real documents are often
// incomplete, so nothing here throws: an entry that is missing, unreadable or of
// an unexpected type gives an empty guard or no value.
//
// Indirect references are resolved in every function that returns an object.

ObjectGuard find_object(DictionaryObjectHandle* dictionary, const std::string& key);
ObjectGuard get_array_item(ArrayObjectHandle* array, size_type index);
size_type get_array_size(ArrayObjectHandle* array);

// A stream converts to its dictionary
DictionaryObjectGuard to_dictionary(ObjectHandle* object);
ArrayObjectGuard to_array(ObjectHandle* object);
std::optional<double> to_number(ObjectHandle* object);
std::optional<std::string> to_name(ObjectHandle* object);

// The decoded bytes of a string, or the data of a stream with its filters applied
std::optional<std::string> to_string_data(ObjectHandle* object);
std::optional<std::string> to_stream_data(ObjectHandle* object);

DictionaryObjectGuard find_dictionary(DictionaryObjectHandle* dictionary, const std::string& key);
ArrayObjectGuard find_array(DictionaryObjectHandle* dictionary, const std::string& key);
std::optional<double> find_number(DictionaryObjectHandle* dictionary, const std::string& key);
std::optional<std::string> find_name(DictionaryObjectHandle* dictionary, const std::string& key);

double get_array_number(ArrayObjectHandle* array, size_type index, double default_value);

// Find an entry of a page, or else of the page tree nodes it inherits from
ObjectGuard find_inherited_object(DictionaryObjectHandle* page, const std::string& key);

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_PDF_OBJECT_H */
