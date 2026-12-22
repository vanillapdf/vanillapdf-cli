#include "utils/object_utils.h"

#include <utility>

namespace vanillapdf {
namespace cli {

ObjectGuard ObjectUtils::FindObject(DictionaryObjectHandle* dictionary, const std::string& key) {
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

    return Resolve(std::move(object));
}

DictionaryObjectGuard ObjectUtils::FindDictionary(DictionaryObjectHandle* dictionary, const std::string& key) {
    auto object = FindObject(dictionary, key);
    return ToDictionary(object);
}

ArrayObjectGuard ObjectUtils::FindArray(DictionaryObjectHandle* dictionary, const std::string& key) {
    auto object = FindObject(dictionary, key);
    return ToArray(object);
}

std::optional<double> ObjectUtils::FindNumber(DictionaryObjectHandle* dictionary, const std::string& key) {
    auto object = FindObject(dictionary, key);
    return ToNumber(object);
}

std::optional<std::string> ObjectUtils::FindName(DictionaryObjectHandle* dictionary, const std::string& key) {
    auto object = FindObject(dictionary, key);
    return ToName(object);
}

ObjectGuard ObjectUtils::FindInheritedObject(DictionaryObjectHandle* page, const std::string& key) {
    auto object = FindObject(page, key);
    auto parent = FindDictionary(page, "Parent");

    for (int i = 0; i < MAXIMUM_PAGE_TREE_DEPTH && !object && parent; i++) {
        object = FindObject(parent, key);
        parent = FindDictionary(parent, "Parent");
    }

    return object;
}

size_type ObjectUtils::GetArraySize(ArrayObjectHandle* array) {
    size_type size = 0;
    if (array == nullptr || ArrayObject_GetSize(array, &size) != VANILLAPDF_ERROR_SUCCESS) {
        return 0;
    }

    return size;
}

ObjectGuard ObjectUtils::GetArrayItem(ArrayObjectHandle* array, size_type index) {
    ObjectGuard object;
    if (array == nullptr || ArrayObject_GetValue(array, index, object.out()) != VANILLAPDF_ERROR_SUCCESS) {
        return ObjectGuard();
    }

    return Resolve(std::move(object));
}

double ObjectUtils::GetArrayNumber(ArrayObjectHandle* array, size_type index, double default_value) {
    auto object = GetArrayItem(array, index);
    auto number = ToNumber(object);
    return number.value_or(default_value);
}

DictionaryObjectGuard ObjectUtils::ToDictionary(ObjectHandle* object) {
    DictionaryObjectGuard dictionary;
    error_type result = VANILLAPDF_ERROR_SUCCESS;
    auto type = GetType(object);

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

ArrayObjectGuard ObjectUtils::ToArray(ObjectHandle* object) {
    ArrayObjectGuard array;
    if (GetType(object) != ObjectType_Array
        || ArrayObject_FromObject(object, array.out()) != VANILLAPDF_ERROR_SUCCESS) {
        return ArrayObjectGuard();
    }

    return array;
}

std::optional<double> ObjectUtils::ToNumber(ObjectHandle* object) {
    auto type = GetType(object);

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

std::optional<std::string> ObjectUtils::ToName(ObjectHandle* object) {
    NameObjectGuard name;
    BufferGuard buffer;
    if (GetType(object) != ObjectType_Name
        || NameObject_FromObject(object, name.out()) != VANILLAPDF_ERROR_SUCCESS
        || NameObject_GetValue(name, buffer.out()) != VANILLAPDF_ERROR_SUCCESS) {
        return std::nullopt;
    }

    return ToData(buffer);
}

std::optional<std::string> ObjectUtils::ToStringData(ObjectHandle* object) {
    StringObjectGuard string_object;
    BufferGuard buffer;
    if (GetType(object) != ObjectType_String
        || StringObject_FromObject(object, string_object.out()) != VANILLAPDF_ERROR_SUCCESS
        || StringObject_GetValue(string_object, buffer.out()) != VANILLAPDF_ERROR_SUCCESS) {
        return std::nullopt;
    }

    return ToData(buffer);
}

std::optional<std::string> ObjectUtils::ToStreamData(ObjectHandle* object) {
    StreamObjectGuard stream;
    BufferGuard buffer;
    if (GetType(object) != ObjectType_Stream
        || StreamObject_FromObject(object, stream.out()) != VANILLAPDF_ERROR_SUCCESS
        || StreamObject_GetBody(stream, buffer.out()) != VANILLAPDF_ERROR_SUCCESS) {
        return std::nullopt;
    }

    return ToData(buffer);
}

ObjectType ObjectUtils::GetType(ObjectHandle* object) {
    ObjectType type = ObjectType_Undefined;
    if (object == nullptr || Object_GetObjectType(object, &type) != VANILLAPDF_ERROR_SUCCESS) {
        return ObjectType_Undefined;
    }

    return type;
}

ObjectGuard ObjectUtils::Resolve(ObjectGuard object) {
    for (int i = 0; i < MAXIMUM_REFERENCE_DEPTH; i++) {
        auto type = GetType(object);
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

std::optional<std::string> ObjectUtils::ToData(const BufferHandle* buffer) {
    string_type data = nullptr;
    size_type size = 0;
    if (Buffer_GetData(buffer, &data, &size) != VANILLAPDF_ERROR_SUCCESS) {
        return std::nullopt;
    }

    return std::string(data, size);
}

} // cli
} // vanillapdf
