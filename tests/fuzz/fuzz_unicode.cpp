#include "text/fonts/glyph_list.h"
#include "utils/unicode_utils.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string_view>

using namespace vanillapdf::cli;

// The data is used as a glyph name, as UTF-16 and as UTF-8
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    std::string_view input(reinterpret_cast<const char*>(data), size);
    text::GlyphList::ToUnicode(input);
    text::GlyphList::ToUnicode(input, text::GlyphNameSet::ZapfDingbats);

    auto text = UnicodeUtils::DecodeUTF16(input);
    auto expanded = UnicodeUtils::ExpandLigatures(text);
    auto encoded = UnicodeUtils::ToUTF8(expanded);

    // Whatever goes in, the output has to be valid
    if (UnicodeUtils::SanitizeUTF8(encoded) != encoded) {
        std::abort();
    }

    auto sanitized = UnicodeUtils::SanitizeUTF8(input);
    if (UnicodeUtils::SanitizeUTF8(sanitized) != sanitized) {
        std::abort();
    }

    return 0;
}
