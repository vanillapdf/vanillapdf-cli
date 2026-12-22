#ifndef _VANILLAPDF_CLI_CMAP_TOKEN_H
#define _VANILLAPDF_CLI_CMAP_TOKEN_H

#include <string>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief A part of a CMap with a meaning of its own.
 */
struct CMapToken {
    enum class Type {
        End,
        String,
        Name,
        Number,
        ArrayBegin,
        ArrayEnd,
        Operator,
    };

    Type type = Type::End;

    // The bytes of a string, or the text of a name, number or operator
    std::string value;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CMAP_TOKEN_H */
