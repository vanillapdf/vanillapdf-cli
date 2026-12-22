#ifndef _VANILLAPDF_CLI_CMAP_TOKENIZER_BASE_H
#define _VANILLAPDF_CLI_CMAP_TOKENIZER_BASE_H

#include "text/fonts/cmap_token.h"

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Provides the tokens of a CMap one after another.
 */
class CMapTokenizerBase {
public:
    virtual ~CMapTokenizerBase() = default;

    /**
     * @brief The next token, which is of type End once there are no more.
     */
    virtual CMapToken Next() = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CMAP_TOKENIZER_BASE_H */
