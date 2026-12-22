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

DictionaryObjectGuard ContentResources::FindGraphicsState(const std::string& name) const {
    auto states = ObjectUtils::FindDictionary(m_dictionary, "ExtGState");
    return ObjectUtils::FindDictionary(states, name);
}

ObjectGuard ContentResources::FindExternalObject(const std::string& name) const {
    auto objects = ObjectUtils::FindDictionary(m_dictionary, "XObject");
    return ObjectUtils::FindObject(objects, name);
}

} // text
} // cli
} // vanillapdf
