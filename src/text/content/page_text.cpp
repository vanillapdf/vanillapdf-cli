#include "text/content/page_text.h"

namespace vanillapdf {
namespace cli {
namespace text {

void PageText::AddProblem(const std::string& problem) {
    bool is_new = known_problems.insert(problem).second;
    if (is_new) {
        problems.push_back(problem);
    }
}

} // text
} // cli
} // vanillapdf
