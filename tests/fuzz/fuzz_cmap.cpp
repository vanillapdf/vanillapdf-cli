#include "text/fonts/cmap_parser.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string_view>

using namespace vanillapdf::cli::text;

// The data is parsed as a CMap, and then split into codes with it
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    std::string_view input(reinterpret_cast<const char*>(data), size);
    auto cmap = CMapParser::Parse(input);

    std::size_t position = 0;
    while (position < input.size()) {
        auto start = position;
        auto code = cmap.ReadCode(input, position);
        cmap.FindUnicode(code.value);
        cmap.FindCID(code.value);

        // Anything else is an endless loop or a read out of bounds
        if (position <= start || position > input.size()) {
            std::abort();
        }
    }

    return 0;
}
