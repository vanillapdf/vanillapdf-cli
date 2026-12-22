#ifndef _VANILLAPDF_CLI_CONTENT_RESOURCES_H
#define _VANILLAPDF_CLI_CONTENT_RESOURCES_H

#include "text/content/font_cache.h"
#include "text/fonts/font_base.h"
#include "utils/handle_guard.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <map>
#include <memory>
#include <string>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief The resources a content stream refers to by name.
 *
 * Every name is looked up only once, including those that are not found, as reading a
 * damaged object again and again takes long. Does not own the resource dictionary.
 */
class ContentResources {
public:
    ContentResources(DictionaryObjectHandle* dictionary, FontCache& font_cache);

    DictionaryObjectHandle* GetDictionary() const;

    std::shared_ptr<const FontBase> FindFont(const std::string& name);

    /**
     * @brief These stay valid as long as the resources, and are null when not found.
     */
    DictionaryObjectHandle* FindGraphicsState(const std::string& name);
    ObjectHandle* FindExternalObject(const std::string& name);

private:
    DictionaryObjectHandle* m_dictionary = nullptr;
    FontCache& m_font_cache;
    std::map<std::string, std::shared_ptr<const FontBase>> m_fonts;
    std::map<std::string, DictionaryObjectGuard> m_graphics_states;
    std::map<std::string, ObjectGuard> m_external_objects;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CONTENT_RESOURCES_H */
