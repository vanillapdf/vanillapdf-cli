#ifndef _VANILLAPDF_CLI_GRAPHICS_STATE_H
#define _VANILLAPDF_CLI_GRAPHICS_STATE_H

#include "text/content/matrix.h"
#include "text/fonts/font_base.h"

#include <memory>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief The part of the graphics state that matters for text.
 */
struct GraphicsState {
    Matrix transformation;
    std::shared_ptr<const FontBase> font;
    double font_size = 0;
    double character_spacing = 0;
    double word_spacing = 0;
    double horizontal_scaling = 1;
    double leading = 0;
    double rise = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_GRAPHICS_STATE_H */
