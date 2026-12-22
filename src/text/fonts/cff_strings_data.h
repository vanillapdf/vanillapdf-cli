#ifndef _VANILLAPDF_CLI_CFF_STRINGS_DATA_H
#define _VANILLAPDF_CLI_CFF_STRINGS_DATA_H

#include <cstddef>

namespace vanillapdf {
namespace cli {
namespace text {

constexpr std::size_t CFF_STANDARD_STRING_COUNT = 391;

// The strings every CFF font can refer to by number without containing them
extern const char* const CFF_STANDARD_STRINGS[CFF_STANDARD_STRING_COUNT];

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CFF_STRINGS_DATA_H */
