#ifndef _VANILLAPDF_CLI_OPERATION_OPERANDS_H
#define _VANILLAPDF_CLI_OPERATION_OPERANDS_H

#include "text/content/matrix.h"
#include "utils/handle_guard.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <string>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief The operands of an operation, read on demand.
 *
 * Does not own the operation. An operand that is missing or of another type is
 * read as zero or as an empty string.
 */
class OperationOperands {
public:
    explicit OperationOperands(ContentOperationGenericHandle* operation);

    double GetNumber(size_type index) const;
    std::string GetName(size_type index) const;
    std::string GetStringData(size_type index) const;

    /**
     * @brief Whether the operands are the six numbers of a matrix.
     */
    bool HasMatrix() const;
    Matrix GetMatrix() const;

private:
    static constexpr size_type MATRIX_SIZE = 6;

    ObjectGuard GetOperand(size_type index) const;

    ContentOperationGenericHandle* m_operation = nullptr;
    size_type m_size = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_OPERATION_OPERANDS_H */
