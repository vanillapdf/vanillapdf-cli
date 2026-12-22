#include "text/fonts/font_factory.h"
#include "text/fonts/composite_font.h"
#include "text/fonts/simple_font.h"
#include "text/fonts/type3_font.h"
#include "utils/object_utils.h"

namespace vanillapdf {
namespace cli {
namespace text {

std::shared_ptr<const FontBase> FontFactory::Create(DictionaryObjectHandle* dictionary) {
    auto subtype = ObjectUtils::FindName(dictionary, "Subtype").value_or("");
    if (subtype == "Type0") {
        return std::make_shared<const CompositeFont>(dictionary);
    }

    if (subtype == "Type3") {
        return std::make_shared<const Type3Font>(dictionary);
    }

    // Type1 and TrueType, and the best guess for a font without a type
    return std::make_shared<const SimpleFont>(dictionary);
}

} // text
} // cli
} // vanillapdf
