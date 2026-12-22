#include "text/fonts/cff_font_program.h"

#include <cstddef>
#include <cstdint>
#include <string_view>

using namespace vanillapdf::cli::text;

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    std::string_view input(reinterpret_cast<const char*>(data), size);
    CFFFontProgram program(input);
    program.ReadEncoding();
    return 0;
}
