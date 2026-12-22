#ifndef _VANILLAPDF_CLI_FONT_CACHE_H
#define _VANILLAPDF_CLI_FONT_CACHE_H

#include "text/fonts/font_base.h"
#include "utils/handle_guard.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <map>
#include <memory>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief The fonts of a document, each loaded once.
 */
class FontCache {
public:
    std::shared_ptr<const FontBase> Load(ObjectHandle* font_object);

private:
    struct Entry {
        // Keeps the object alive, as its address identifies the font
        ObjectGuard object;
        std::shared_ptr<const FontBase> font;
    };

    std::map<const ObjectHandle*, Entry> m_entries;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_FONT_CACHE_H */
