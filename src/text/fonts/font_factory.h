#ifndef _VANILLAPDF_CLI_FONT_FACTORY_H
#define _VANILLAPDF_CLI_FONT_FACTORY_H

#include "text/fonts/font_base.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <memory>

namespace vanillapdf {
namespace cli {
namespace text {

class FontFactory {
public:
    /**
     * @brief Loads a font dictionary.
     *
     * Missing or broken entries degrade the result, but never fail.
     */
    static std::shared_ptr<const FontBase> Create(DictionaryObjectHandle* dictionary);
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_FONT_FACTORY_H */
