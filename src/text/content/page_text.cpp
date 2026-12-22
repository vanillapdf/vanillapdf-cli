#include "text/content/page_text.h"

namespace vanillapdf {
namespace cli {
namespace text {

void PageText::AddProblem(const std::string& problem) {
    if (problems.size() < MAXIMUM_PROBLEM_COUNT) {
        problems.push_back(problem);
    }
}

} // text
} // cli
} // vanillapdf
