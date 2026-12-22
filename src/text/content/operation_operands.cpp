#include "text/content/operation_operands.h"
#include "utils/error.h"
#include "utils/object_utils.h"

namespace vanillapdf {
namespace cli {
namespace text {

OperationOperands::OperationOperands(ContentOperationGenericHandle* operation) : m_operation(operation) {
    THROW_IF_NOT_SUCCESS(ContentOperationGeneric_GetOperandsSize(operation, &m_size),
        "Failed to get operand count");
}

ObjectGuard OperationOperands::GetOperand(size_type index) const {
    ObjectGuard result;
    if (m_size <= index
        || ContentOperationGeneric_GetOperandAt(m_operation, index, result.out()) != VANILLAPDF_ERROR_SUCCESS) {
        return ObjectGuard();
    }

    return result;
}

double OperationOperands::GetNumber(size_type index) const {
    auto operand = GetOperand(index);
    return ObjectUtils::ToNumber(operand).value_or(0);
}

std::string OperationOperands::GetName(size_type index) const {
    auto operand = GetOperand(index);
    return ObjectUtils::ToName(operand).value_or("");
}

std::string OperationOperands::GetStringData(size_type index) const {
    auto operand = GetOperand(index);
    return ObjectUtils::ToStringData(operand).value_or("");
}

bool OperationOperands::HasMatrix() const {
    return m_size == MATRIX_SIZE;
}

Matrix OperationOperands::GetMatrix() const {
    return Matrix(GetNumber(0), GetNumber(1), GetNumber(2), GetNumber(3), GetNumber(4), GetNumber(5));
}

} // text
} // cli
} // vanillapdf
