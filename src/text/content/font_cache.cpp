#include "text/content/font_cache.h"
#include "text/fonts/font_factory.h"
#include "utils/error.h"
#include "utils/object_utils.h"

#include <utility>

namespace vanillapdf {
namespace cli {
namespace text {

std::shared_ptr<const FontBase> FontCache::Load(ObjectHandle* font_object) {
    auto cached = m_entries.find(font_object);
    if (cached != m_entries.end()) {
        return cached->second.font;
    }

    auto dictionary = ObjectUtils::ToDictionary(font_object);
    auto font = FontFactory::Create(dictionary);
    if (!dictionary) {
        // Not cached, as there is no object that could identify it
        return font;
    }

    // A second reference to the same object, which the entry owns
    ObjectGuard object;
    THROW_IF_NOT_SUCCESS(DictionaryObject_ToObject(dictionary, object.out()), "Failed to convert font");

    const ObjectHandle* identity = object;
    Entry entry;
    entry.object = std::move(object);
    entry.font = font;
    m_entries[identity] = std::move(entry);
    return font;
}

} // text
} // cli
} // vanillapdf
