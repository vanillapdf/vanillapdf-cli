#include "text/fonts/type1_font_program.h"

#include <cstddef>
#include <cstdint>
#include <string_view>

using namespace vanillapdf::cli::text;

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    std::string_view input(reinterpret_cast<const char*>(data), size);
    Type1FontProgram program(input);
    program.ReadEncoding();
    return 0;
}
