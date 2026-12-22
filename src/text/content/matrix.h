#ifndef _VANILLAPDF_CLI_MATRIX_H
#define _VANILLAPDF_CLI_MATRIX_H

namespace vanillapdf {
namespace cli {
namespace text {

struct Point {
    double x = 0;
    double y = 0;
};

/**
 * @brief The transformation [a b c d e f] of ISO 32000 8.3.3.
 */
class Matrix {
public:
    /**
     * @brief The transformation that changes nothing.
     */
    Matrix() = default;

    Matrix(double a, double b, double c, double d, double e, double f);

    static Matrix CreateTranslation(double x, double y);

    /**
     * @brief The transformation that applies this one first and then \p next.
     */
    Matrix Then(const Matrix& next) const;

    Point TransformPoint(double x, double y) const;

    /**
     * @brief Transforms a distance, which translation does not affect.
     */
    Point TransformVector(double x, double y) const;

private:
    double m_a = 1;
    double m_b = 0;
    double m_c = 0;
    double m_d = 1;
    double m_e = 0;
    double m_f = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_MATRIX_H */
