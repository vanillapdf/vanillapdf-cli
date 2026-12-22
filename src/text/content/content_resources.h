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
 * Does not own the resource dictionary.
 */
class ContentResources {
public:
    ContentResources(DictionaryObjectHandle* dictionary, FontCache& font_cache);

    DictionaryObjectHandle* GetDictionary() const;

    std::shared_ptr<const FontBase> FindFont(const std::string& name);
    DictionaryObjectGuard FindGraphicsState(const std::string& name) const;
    ObjectGuard FindExternalObject(const std::string& name) const;

private:
    DictionaryObjectHandle* m_dictionary = nullptr;
    FontCache& m_font_cache;
    std::map<std::string, std::shared_ptr<const FontBase>> m_fonts;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CONTENT_RESOURCES_H */
