#include "text/content/matrix.h"

namespace vanillapdf {
namespace cli {
namespace text {

Matrix::Matrix(double a, double b, double c, double d, double e, double f)
    : m_a(a), m_b(b), m_c(c), m_d(d), m_e(e), m_f(f) {
}

Matrix Matrix::CreateTranslation(double x, double y) {
    return Matrix(1, 0, 0, 1, x, y);
}

Matrix Matrix::Then(const Matrix& next) const {
    Matrix result;
    result.m_a = m_a * next.m_a + m_b * next.m_c;
    result.m_b = m_a * next.m_b + m_b * next.m_d;
    result.m_c = m_c * next.m_a + m_d * next.m_c;
    result.m_d = m_c * next.m_b + m_d * next.m_d;
    result.m_e = m_e * next.m_a + m_f * next.m_c + next.m_e;
    result.m_f = m_e * next.m_b + m_f * next.m_d + next.m_f;
    return result;
}

Point Matrix::TransformPoint(double x, double y) const {
    Point result;
    result.x = x * m_a + y * m_c + m_e;
    result.y = x * m_b + y * m_d + m_f;
    return result;
}

Point Matrix::TransformVector(double x, double y) const {
    Point result;
    result.x = x * m_a + y * m_c;
    result.y = x * m_b + y * m_d;
    return result;
}

} // text
} // cli
} // vanillapdf
