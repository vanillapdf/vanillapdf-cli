#include "utils/output_path.h"
#include "utils/error.h"

#include <filesystem>
#include <system_error>

namespace vanillapdf {
namespace cli {

void check_output_path(const std::string& output, const std::vector<std::string>& inputs) {
    for (const auto& input : inputs) {
        // Fails when there is no output file yet, which is the usual case and fine
        std::error_code error;
        bool is_same_file = std::filesystem::equivalent(input, output, error);
        if (!error && is_same_file) {
            throw PdfException(VANILLAPDF_ERROR_PARAMETER_VALUE, "The output file is the input file");
        }
    }
}

} // cli
} // vanillapdf
