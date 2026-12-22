#include "text/content/content_resources.h"
#include "utils/object_utils.h"

namespace vanillapdf {
namespace cli {
namespace text {

ContentResources::ContentResources(DictionaryObjectHandle* dictionary, FontCache& font_cache)
    : m_dictionary(dictionary), m_font_cache(font_cache) {
}

DictionaryObjectHandle* ContentResources::GetDictionary() const {
    return m_dictionary;
}

std::shared_ptr<const FontBase> ContentResources::FindFont(const std::string& name) {
    auto known_font = m_fonts.find(name);
    if (known_font != m_fonts.end()) {
        return known_font->second;
    }

    auto font_dictionary = ObjectUtils::FindDictionary(m_dictionary, "Font");
    auto font_object = ObjectUtils::FindObject(font_dictionary, name);
    auto font = m_font_cache.Load(font_object);
    m_fonts[name] = font;
    return font;
}

DictionaryObjectHandle* ContentResources::FindGraphicsState(const std::string& name) {
    auto known_state = m_graphics_states.find(name);
    if (known_state != m_graphics_states.end()) {
        return known_state->second;
    }

    auto states = ObjectUtils::FindDictionary(m_dictionary, "ExtGState");
    auto& state = m_graphics_states[name];
    state = ObjectUtils::FindDictionary(states, name);
    return state;
}

ObjectHandle* ContentResources::FindExternalObject(const std::string& name) {
    auto known_object = m_external_objects.find(name);
    if (known_object != m_external_objects.end()) {
        return known_object->second;
    }

    auto objects = ObjectUtils::FindDictionary(m_dictionary, "XObject");
    auto& object = m_external_objects[name];
    object = ObjectUtils::FindObject(objects, name);
    return object;
}

} // text
} // cli
} // vanillapdf
