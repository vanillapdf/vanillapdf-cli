#include "text/content/page_geometry.h"
#include "utils/object_utils.h"

#include <algorithm>
#include <cmath>

namespace vanillapdf {
namespace cli {
namespace text {

PageGeometry::PageGeometry(DictionaryObjectHandle* page)
    : m_box(FindVisibleBox(page)), m_rotation(FindRotation(page)) {
}

double PageGeometry::GetWidth() const {
    return IsSideways() ? m_box.top - m_box.bottom : m_box.right - m_box.left;
}

double PageGeometry::GetHeight() const {
    return IsSideways() ? m_box.right - m_box.left : m_box.top - m_box.bottom;
}

int PageGeometry::GetRotation() const {
    return m_rotation;
}

bool PageGeometry::IsSideways() const {
    return m_rotation == 90 || m_rotation == 270;
}

Matrix PageGeometry::GetTransformation() const {
    switch (m_rotation) {
        case 90:  return Matrix(0, 1, 1, 0, -m_box.bottom, -m_box.left);
        case 180: return Matrix(-1, 0, 0, 1, m_box.right, -m_box.bottom);
        case 270: return Matrix(0, -1, -1, 0, m_box.top, m_box.right);
        default:  return Matrix(1, 0, 0, -1, -m_box.left, m_box.top);
    }
}

bool PageGeometry::Box::IsEmpty() const {
    return right <= left || top <= bottom;
}

std::optional<PageGeometry::Box> PageGeometry::FindBox(DictionaryObjectHandle* page, const std::string& key) {
    auto object = ObjectUtils::FindInheritedObject(page, key);
    auto array = ObjectUtils::ToArray(object);
    if (ObjectUtils::GetArraySize(array) != 4) {
        return std::nullopt;
    }

    // Any two opposite corners are allowed
    auto first_x = ObjectUtils::GetArrayNumber(array, 0, 0);
    auto first_y = ObjectUtils::GetArrayNumber(array, 1, 0);
    auto second_x = ObjectUtils::GetArrayNumber(array, 2, 0);
    auto second_y = ObjectUtils::GetArrayNumber(array, 3, 0);

    Box result;
    result.left = std::min(first_x, second_x);
    result.bottom = std::min(first_y, second_y);
    result.right = std::max(first_x, second_x);
    result.top = std::max(first_y, second_y);
    if (result.IsEmpty()) {
        return std::nullopt;
    }

    return result;
}

PageGeometry::Box PageGeometry::FindVisibleBox(DictionaryObjectHandle* page) {
    Box default_box;
    default_box.right = DEFAULT_WIDTH;
    default_box.top = DEFAULT_HEIGHT;

    auto media_box = FindBox(page, "MediaBox").value_or(default_box);
    auto crop_box = FindBox(page, "CropBox").value_or(media_box);

    Box result;
    result.left = std::max(media_box.left, crop_box.left);
    result.bottom = std::max(media_box.bottom, crop_box.bottom);
    result.right = std::min(media_box.right, crop_box.right);
    result.top = std::min(media_box.top, crop_box.top);
    return result.IsEmpty() ? media_box : result;
}

int PageGeometry::FindRotation(DictionaryObjectHandle* page) {
    auto object = ObjectUtils::FindInheritedObject(page, "Rotate");
    auto degrees = std::fmod(ObjectUtils::ToNumber(object).value_or(0), 360);
    auto quarter_turns = (static_cast<int>(degrees) / 90 + 4) % 4;
    return quarter_turns * 90;
}

} // text
} // cli
} // vanillapdf
