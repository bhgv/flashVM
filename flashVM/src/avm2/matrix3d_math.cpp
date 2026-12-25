/* Copyright (c) 2026 bhgv
 * EN: Compose, invert and apply column-major homogeneous transformations.
 * RU: Составлять, обращать и применять однородные преобразования по столбцам.
 */
#include "matrix3d_math.hpp"
#include "../core/scene_numeric.hpp"
#include "../standard/math_constants.h"
#include <cmath>
#include <limits>

namespace fvm_avm2
{
namespace
{
using fvm_scene_detail::coefficient;
const unsigned int Order = FVM_MATRIX3D_ORDER; /* Column stride in rawData. */
const unsigned int Spatial = FVM_MATRIX3D_COMPONENTS; /* Rows preceding the homogeneous row. */


/* EN: Return a signed minor after omitting the selected row and column.
 * RU: Вернуть минор со знаком после удаления выбранных строки и столбца. */
double cofactor(const Matrix3DData &matrix, unsigned int row, unsigned int column)
{
    double minor[Spatial * Spatial];
    unsigned int at = 0;
    for (unsigned int c = 0; c < Order; ++c)
    {
        if (c != column)
        {
            for (unsigned int r = 0; r < Order; ++r)
            {
                if (r != row)
                {
                    minor[at++] = matrix.values[c * Order + r];
                }
            }
        }
    }
    const double result = minor[0] * (minor[4] * minor[8] - minor[7] * minor[5]) -
        minor[3] * (minor[1] * minor[8] - minor[7] * minor[2]) +
        minor[6] * (minor[1] * minor[5] - minor[4] * minor[2]);
    return (row + column) % 2 ? -result : result;
}


/* EN: Expand along the homogeneous row, retaining precision for the inverse.
 * RU: Разложить по однородной строке, сохранив точность для обращения. */
double determinant_of(const Matrix3DData &matrix)
{
    double result = 0;
    for (unsigned int c = 0; c < Order; ++c)
    {
        const double entry = matrix.values[c * Order + Spatial];
        if (entry != 0 || c == Spatial)
        {
            result += entry * cofactor(matrix, Spatial, c);
        }
    }
    return result;
}
}


/* EN/RU: See matrix3d_math.hpp. / См. matrix3d_math.hpp. */
Matrix3DData::Matrix3DData()
{
    for (unsigned int i = 0; i < FVM_MATRIX3D_ELEMENTS; ++i)
    {
        values[i] = i / Order == i % Order ? 1.0f : 0.0f;
    }
}


/* EN/RU: See matrix3d_math.hpp. / См. matrix3d_math.hpp. */
Vector3DData Matrix3DData::position() const
{
    const Vector3DData xyz = {values[12], values[13], values[14], 0};
    return xyz;
}


/* EN/RU: See matrix3d_math.hpp. / См. matrix3d_math.hpp. */
void Matrix3DData::set_position(const Vector3DData &value)
{
    values[12] = coefficient(value.x);
    values[13] = coefficient(value.y);
    values[14] = coefficient(value.z);
}


/* EN/RU: See matrix3d_math.hpp. / См. matrix3d_math.hpp. */
void Matrix3DData::compose(const Matrix3DData &other, bool prepend)
{
    const float *left = prepend ? values : other.values;
    const float *right = prepend ? other.values : values;
    Matrix3DData product;
    for (unsigned int c = 0; c < Order; ++c)
    {
        for (unsigned int r = 0; r < Order; ++r)
        {
            float sum = 0;
            for (unsigned int k = 0; k < Order; ++k)
            {
                sum += left[k * Order + r] * right[c * Order + k];
            }
            product.values[c * Order + r] = sum;
        }
    }
    *this = product;
}


/* EN/RU: See matrix3d_math.hpp. / См. matrix3d_math.hpp. */
void Matrix3DData::translate(const Vector3DData &offset, bool prepend)
{
    const float dx = coefficient(offset.x), dy = coefficient(offset.y), dz = coefficient(offset.z);
    if (!prepend)
    {
        values[12] += dx;
        values[13] += dy;
        values[14] += dz;
        return;
    }
    for (unsigned int r = 0; r < Order; ++r)
    {
        values[12 + r] += values[r] * dx + values[4 + r] * dy + values[8 + r] * dz;
    }
}


/* EN/RU: See matrix3d_math.hpp. / См. matrix3d_math.hpp. */
void Matrix3DData::scale(const Vector3DData &factors, bool prepend)
{
    const float scale[] = {coefficient(factors.x), coefficient(factors.y), coefficient(factors.z)};
    for (unsigned int i = 0; i < Spatial; ++i)
    {
        for (unsigned int j = 0; j < Order; ++j)
        {
            values[prepend ? i * Order + j : j * Order + i] *= scale[i];
        }
    }
}


/* EN/RU: See matrix3d_math.hpp. / См. matrix3d_math.hpp. */
void Matrix3DData::rotate(double degrees, Vector3DData axis, const Vector3DData &pivot, bool prepend)
{
    axis.normalize();
    const double radians = degrees * (FVM_MATH_CONSTANT_PI / 180.0);
    const double cosine = std::cos(radians), sine = std::sin(radians), offset = 1 - cosine;
    const double x = axis.x, y = axis.y, z = axis.z;
    Matrix3DData rotation;
    rotation.values[0] = coefficient(cosine + offset * x * x);
    rotation.values[1] = coefficient(offset * y * x + sine * z);
    rotation.values[2] = coefficient(offset * z * x - sine * y);
    rotation.values[4] = coefficient(offset * x * y - sine * z);
    rotation.values[5] = coefficient(cosine + offset * y * y);
    rotation.values[6] = coefficient(offset * z * y + sine * x);
    rotation.values[8] = coefficient(offset * x * z + sine * y);
    rotation.values[9] = coefficient(offset * y * z - sine * x);
    rotation.values[10] = coefficient(cosine + offset * z * z);
    rotation.set_position(pivot.subtract(rotation.transform(pivot, true)));
    compose(rotation, prepend);
}


/* EN/RU: See matrix3d_math.hpp. / См. matrix3d_math.hpp. */
Vector3DData Matrix3DData::transform(const Vector3DData &input, bool delta, bool packed) const
{
    double output[Order];
    for (unsigned int r = 0; r < Order; ++r)
    {
        if (packed)
        {
            output[r] = values[r] * input.x + values[4 + r] * input.y + values[8 + r] * input.z;
            if (!delta)
            {
                output[r] += values[12 + r];
            }
        }
        else
        {
            const float dot = values[r] * coefficient(input.x) + values[4 + r] * coefficient(input.y) +
                values[8 + r] * coefficient(input.z);
            output[r] = delta ? dot : dot + values[12 + r];
        }
    }
    const Vector3DData result = {output[0], output[1], output[2], output[3]};
    return result;
}


/* EN/RU: See matrix3d_math.hpp. / См. matrix3d_math.hpp. */
void Matrix3DData::transpose()
{
    for (unsigned int c = 0; c < Order; ++c)
    {
        for (unsigned int r = 0; r < c; ++r)
        {
            const float saved = values[c * Order + r];
            values[c * Order + r] = values[r * Order + c];
            values[r * Order + c] = saved;
        }
    }
}


/* EN/RU: See matrix3d_math.hpp. / См. matrix3d_math.hpp. */
double Matrix3DData::determinant() const
{
    return coefficient(determinant_of(*this));
}


/* EN/RU: See matrix3d_math.hpp. / См. matrix3d_math.hpp. */
bool Matrix3DData::invert()
{
    const double determinant = determinant_of(*this);
    if (determinant == 0 || determinant != determinant ||
        std::fabs(determinant) > std::numeric_limits<double>::max())
    {
        return false;
    }
    Matrix3DData inverse;
    for (unsigned int c = 0; c < Order; ++c)
    {
        for (unsigned int r = 0; r < Order; ++r)
        {
            inverse.values[c * Order + r] = coefficient(cofactor(*this, c, r) / determinant);
        }
    }
    *this = inverse;
    return true;
}
}
