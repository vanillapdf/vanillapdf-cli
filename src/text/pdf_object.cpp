#include "text/pdf_object.h"

#include <utility>

namespace vanillapdf {
namespace cli {

namespace {

// A reference can lead to another one, but a longer chain is a loop
const int MAXIMUM_REFERENCE_DEPTH = 8;

const int MAXIMUM_PAGE_TREE_DEPTH = 64;

ObjectType object_type(ObjectHandle* object) {
    ObjectType type = ObjectType_Undefined;
    if (object == nullptr || Object_GetObjectType(object, &type) != VANILLAPDF_ERROR_SUCCESS) {
        return ObjectType_Undefined;
    }

    return type;
}

// Follow indirect references to the object itself. Null is the same as missing.
ObjectGuard resolve(ObjectGuard object) {
    for (int i = 0; i < MAXIMUM_REFERENCE_DEPTH; i++) {
        auto type = object_type(object);
        if (type == ObjectType_Undefined || type == ObjectType_Null) {
            return ObjectGuard();
        }

        if (type != ObjectType_IndirectReference) {
            return object;
        }

        IndirectReferenceObjectGuard reference;
        if (IndirectReferenceObject_FromObject(object, reference.out()) != VANILLAPDF_ERROR_SUCCESS) {
            return ObjectGuard();
        }

        ObjectGuard target;
        if (IndirectReferenceObject_GetReferencedObject(reference, target.out()) != VANILLAPDF_ERROR_SUCCESS) {
            return ObjectGuard();
        }

        object = std::move(target);
    }

    return ObjectGuard();
}

std::optional<std::string> to_data(const BufferHandle* buffer) {
    string_type data = nullptr;
    size_type size = 0;
    if (Buffer_GetData(buffer, &data, &size) != VANILLAPDF_ERROR_SUCCESS) {
        return std::nullopt;
    }

    return std::string(data, size);
}

} // namespace

ObjectGuard find_object(DictionaryObjectHandle* dictionary, const std::string& key) {
    if (dictionary == nullptr) {
        return ObjectGuard();
    }

    NameObjectGuard name;
    if (NameObject_CreateFromDecodedString(key.c_str(), name.out()) != VANILLAPDF_ERROR_SUCCESS) {
        return ObjectGuard();
    }

    ObjectGuard object;
    boolean_type found = VANILLAPDF_RV_FALSE;
    error_type result = DictionaryObject_TryFind(dictionary, name, &found, object.out());
    if (result != VANILLAPDF_ERROR_SUCCESS || found != VANILLAPDF_RV_TRUE) {
        return ObjectGuard();
    }

    return resolve(std::move(object));
}

ObjectGuard get_array_item(ArrayObjectHandle* array, size_type index) {
    ObjectGuard object;
    if (array == nullptr || ArrayObject_GetValue(array, index, object.out()) != VANILLAPDF_ERROR_SUCCESS) {
        return ObjectGuard();
    }

    return resolve(std::move(object));
}

size_type get_array_size(ArrayObjectHandle* array) {
    size_type size = 0;
    if (array == nullptr || ArrayObject_GetSize(array, &size) != VANILLAPDF_ERROR_SUCCESS) {
        return 0;
    }

    return size;
}

DictionaryObjectGuard to_dictionary(ObjectHandle* object) {
    DictionaryObjectGuard dictionary;
    error_type result = VANILLAPDF_ERROR_SUCCESS;
    auto type = object_type(object);

    if (type == ObjectType_Dictionary) {
        result = DictionaryObject_FromObject(object, dictionary.out());
    } else if (type == ObjectType_Stream) {
        StreamObjectGuard stream;
        result = StreamObject_FromObject(object, stream.out());
        if (result == VANILLAPDF_ERROR_SUCCESS) {
            result = StreamObject_GetHeader(stream, dictionary.out());
        }
    }

    if (result != VANILLAPDF_ERROR_SUCCESS) {
        return DictionaryObjectGuard();
    }

    return dictionary;
}

ArrayObjectGuard to_array(ObjectHandle* object) {
    ArrayObjectGuard array;
    if (object_type(object) != ObjectType_Array
        || ArrayObject_FromObject(object, array.out()) != VANILLAPDF_ERROR_SUCCESS) {
        return ArrayObjectGuard();
    }

    return array;
}

std::optional<double> to_number(ObjectHandle* object) {
    auto type = object_type(object);

    if (type == ObjectType_Integer) {
        IntegerObjectGuard integer;
        bigint_type value = 0;
        if (IntegerObject_FromObject(object, integer.out()) == VANILLAPDF_ERROR_SUCCESS
            && IntegerObject_GetIntegerValue(integer, &value) == VANILLAPDF_ERROR_SUCCESS) {
            return static_cast<double>(value);
        }
    }

    if (type == ObjectType_Real) {
        RealObjectGuard real;
        real_type value = 0;
        if (RealObject_FromObject(object, real.out()) == VANILLAPDF_ERROR_SUCCESS
            && RealObject_GetValue(real, &value) == VANILLAPDF_ERROR_SUCCESS) {
            return static_cast<double>(value);
        }
    }

    return std::nullopt;
}

std::optional<std::string> to_name(ObjectHandle* object) {
    NameObjectGuard name;
    BufferGuard buffer;
    if (object_type(object) != ObjectType_Name
        || NameObject_FromObject(object, name.out()) != VANILLAPDF_ERROR_SUCCESS
        || NameObject_GetValue(name, buffer.out()) != VANILLAPDF_ERROR_SUCCESS) {
        return std::nullopt;
    }

    return to_data(buffer);
}

std::optional<std::string> to_string_data(ObjectHandle* object) {
    StringObjectGuard string_object;
    BufferGuard buffer;
    if (object_type(object) != ObjectType_String
        || StringObject_FromObject(object, string_object.out()) != VANILLAPDF_ERROR_SUCCESS
        || StringObject_GetValue(string_object, buffer.out()) != VANILLAPDF_ERROR_SUCCESS) {
        return std::nullopt;
    }

    return to_data(buffer);
}

std::optional<std::string> to_stream_data(ObjectHandle* object) {
    StreamObjectGuard stream;
    BufferGuard buffer;
    if (object_type(object) != ObjectType_Stream
        || StreamObject_FromObject(object, stream.out()) != VANILLAPDF_ERROR_SUCCESS
        || StreamObject_GetBody(stream, buffer.out()) != VANILLAPDF_ERROR_SUCCESS) {
        return std::nullopt;
    }

    return to_data(buffer);
}

DictionaryObjectGuard find_dictionary(DictionaryObjectHandle* dictionary, const std::string& key) {
    auto object = find_object(dictionary, key);
    return to_dictionary(object);
}

ArrayObjectGuard find_array(DictionaryObjectHandle* dictionary, const std::string& key) {
    auto object = find_object(dictionary, key);
    return to_array(object);
}

std::optional<double> find_number(DictionaryObjectHandle* dictionary, const std::string& key) {
    auto object = find_object(dictionary, key);
    return to_number(object);
}

std::optional<std::string> find_name(DictionaryObjectHandle* dictionary, const std::string& key) {
    auto object = find_object(dictionary, key);
    return to_name(object);
}

double get_array_number(ArrayObjectHandle* array, size_type index, double default_value) {
    auto object = get_array_item(array, index);
    auto number = to_number(object);
    return number.value_or(default_value);
}

ObjectGuard find_inherited_object(DictionaryObjectHandle* page, const std::string& key) {
    auto object = find_object(page, key);
    auto parent = find_dictionary(page, "Parent");

    for (int i = 0; i < MAXIMUM_PAGE_TREE_DEPTH && !object && parent; i++) {
        object = find_object(parent, key);
        parent = find_dictionary(parent, "Parent");
    }

    return object;
}

} // cli
} // vanillapdf
