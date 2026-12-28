#ifndef _VANILLAPDF_CLI_OUTPUT_PATH_H
#define _VANILLAPDF_CLI_OUTPUT_PATH_H

#include <string>
#include <vector>

namespace vanillapdf {
namespace cli {

// Refuse to write the output over one of the files it is made from. Documents are
// read while the output is written, so that would destroy them. Call this before the
// output is created. Throws PdfException when the output is one of the inputs, even
// if the paths are spelled differently or one is a link to the other.
void check_output_path(const std::string& output, const std::vector<std::string>& inputs);

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_OUTPUT_PATH_H */
