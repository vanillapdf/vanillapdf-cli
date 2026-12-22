#ifndef _VANILLAPDF_CLI_ENCODING_TABLES_DATA_H
#define _VANILLAPDF_CLI_ENCODING_TABLES_DATA_H

namespace vanillapdf {
namespace cli {
namespace text {

// Character code to glyph name, nullptr where the encoding is undefined
extern const char* const STANDARD_ENCODING[256];
extern const char* const WIN_ANSI_ENCODING[256];
extern const char* const MAC_ROMAN_ENCODING[256];
extern const char* const MAC_EXPERT_ENCODING[256];
extern const char* const SYMBOL_ENCODING[256];
extern const char* const ZAPF_DINGBATS_ENCODING[256];

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_ENCODING_TABLES_DATA_H */
