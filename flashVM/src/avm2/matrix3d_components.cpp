/* Copyright (c) 2026 bhgv
 * EN: Extract a right-handed basis and convert between affine Matrix3D orientation styles.
 * RU: Восстанавливать правый базис и преобразовывать формы ориентации аффинной Matrix3D.
 */
#include "matrix3d_components.hpp"
#include "../core/scene_numeric.hpp"
#include <cmath>

namespace fvm_avm2
{
namespace
{
using fvm_scene_detail::coefficient;
const double ParallelLimit = 1e-12; /* Relative residual below which a direction is indeterminate. */
const double UnitTolerance = 1e-5; /* Allow binary32 rounding of a unit quaternion. */


/* EN: Describe a right-handed coordinate frame after removing column scales.
 * RU: Представить правый базис после отделения масштабов столбцов. */
struct Basis
{
    Vector3DData x; /* First column. */
    Vector3DData y; /* Second column. */
    Vector3DData z; /* Third column. */
};


/* EN: Read one spatial column, ignoring the projective row.
 * RU: Прочитать пространственный столбец без проективной строки. */
Vector3DData column(const Matrix3DData &matrix, unsigned int index)
{
    const float *data = matrix.values + index * FVM_MATRIX3D_ORDER;
    const Vector3DData result = {data[0], data[1], data[2], 0};
    return result;
}


/* EN: Remove the projection onto an already normalized direction.
 * RU: Удалить проекцию на уже нормированное направление. */
Vector3DData residual(const Vector3DData &v, Vector3DData direction)
{
    direction.scale(v.dot(direction));
    return v.subtract(direction);
}


/* EN: Complete a collapsed axis using a nonparallel cardinal direction.
 * RU: Дополнить вырожденную ось непараллельным координатным направлением. */
Vector3DData perpendicular(const Vector3DData &direction)
{
    const Vector3DData horizontal = {1, 0, 0, 0};
    const Vector3DData vertical = {0, 1, 0, 0};
    Vector3DData axis = residual(std::fabs(direction.x) < 0.75 ? horizontal : vertical, direction);
    axis.normalize();
    return axis;
}


/* EN: Orthogonalize the columns in X/Y/Z order. Preserve a surviving direction
 * when a scale is zero. The last signed projection captures handedness.
 * RU: Ортогонализовать столбцы по порядку X/Y/Z. При нулевом масштабе сохранить
 * уцелевшее направление. Знак последней проекции определяет ориентацию базиса. */
Basis extract_basis(const Matrix3DData &matrix, Vector3DData &scale)
{
    Basis basis = {column(matrix, 0), column(matrix, 1), column(matrix, 2)};
    scale.x = basis.x.normalize();
    if (scale.x == 0)
    {
        basis.x = basis.y.cross(basis.z);
        if (basis.x.normalize() == 0)
        {
            Vector3DData direction = basis.y.length() > 0 ? basis.y : basis.z;
            direction.normalize();
            basis.x = perpendicular(direction);
        }
    }
    const double original_y = basis.y.length();
    basis.y = residual(basis.y, basis.x);
    scale.y = basis.y.normalize();
    if (scale.y <= ParallelLimit * original_y)
    {
        scale.y = 0;
        basis.y = basis.z.cross(basis.x);
        if (basis.y.normalize() == 0)
        {
            basis.y = perpendicular(basis.x);
        }
    }
    const Vector3DData last = basis.x.cross(basis.y);
    scale.z = basis.z.dot(last);
    scale.w = 0;
    basis.z = last;
    return basis;
}


/* EN: Extract XYZ Euler angles. At gimbal lock absorb the remaining rotation in x.
 * RU: Извлечь углы Эйлера XYZ. При совпадении осей перенести оставшийся поворот в x. */
Vector3DData euler(const Basis &basis)
{
    const double horizontal = std::sqrt(basis.x.x * basis.x.x + basis.x.y * basis.x.y);
    const bool locked = horizontal <= ParallelLimit;
    const Vector3DData rotation = {
        locked ? std::atan2(-basis.z.y, basis.y.y) : std::atan2(basis.y.z, basis.z.z),
        std::atan2(-basis.x.z, horizontal),
        locked ? 0 : std::atan2(basis.x.y, basis.x.x),
        0
    };
    return rotation;
}


/* EN: Read a quaternion from the trace or the largest diagonal, retaining its original sign.
 * RU: Получить кватернион по следу или наибольшему диагональному элементу, сохранив исходный знак. */
Vector3DData quaternion(const Basis &basis)
{
    const Vector3DData &x = basis.x, &y = basis.y, &z = basis.z;
    const double trace = x.x + y.y + z.z;
    Vector3DData q;
    if (trace > 0)
    {
        const double factor = 2 * std::sqrt(1 + trace);
        q.w = factor / 4;
        q.x = (y.z - z.y) / factor;
        q.y = (z.x - x.z) / factor;
        q.z = (x.y - y.x) / factor;
    }
    else if (x.x > y.y && x.x > z.z)
    {
        const double factor = 2 * std::sqrt(1 + x.x - y.y - z.z);
        q.x = factor / 4;
        q.y = (y.x + x.y) / factor;
        q.z = (z.x + x.z) / factor;
        q.w = (y.z - z.y) / factor;
    }
    else if (y.y > z.z)
    {
        const double factor = 2 * std::sqrt(1 + y.y - x.x - z.z);
        q.x = (y.x + x.y) / factor;
        q.y = factor / 4;
        q.z = (z.y + y.z) / factor;
        q.w = (z.x - x.z) / factor;
    }
    else
    {
        const double factor = 2 * std::sqrt(1 + z.z - x.x - y.y);
        q.x = (z.x + x.z) / factor;
        q.y = (z.y + y.z) / factor;
        q.z = factor / 4;
        q.w = (x.y - y.x) / factor;
    }
    const double factor = 1 / std::sqrt(q.dot(q) + q.w * q.w);
    q.scale(factor);
    q.w *= factor;
    return q;
}


/* EN: Apply the Matrix3D coefficient precision to all four output components.
 * RU: Применить точность коэффициентов Matrix3D к четырём выходным компонентам. */
void narrow(Vector3DData &value)
{
    value.x = coefficient(value.x);
    value.y = coefficient(value.y);
    value.z = coefficient(value.z);
    value.w = coefficient(value.w);
}


/* EN: Construct the spatial block for a Z-Y-X product of radian rotations.
 * RU: Сформировать пространственный блок произведения поворотов Z-Y-X в радианах. */
void set_euler(Matrix3DData &matrix, const Vector3DData &r)
{
    const double cx = std::cos(r.x), sx = std::sin(r.x);
    const double cy = std::cos(r.y), sy = std::sin(r.y);
    const double cz = std::cos(r.z), sz = std::sin(r.z);
    matrix.values[0] = coefficient(cy * cz);
    matrix.values[1] = coefficient(cy * sz);
    matrix.values[2] = coefficient(-sy);
    matrix.values[4] = coefficient(cz * sy * sx - sz * cx);
    matrix.values[5] = coefficient(sz * sy * sx + cz * cx);
    matrix.values[6] = coefficient(cy * sx);
    matrix.values[8] = coefficient(cz * sy * cx + sz * sx);
    matrix.values[9] = coefficient(sz * sy * cx - cz * sx);
    matrix.values[10] = coefficient(cy * cx);
}


/* EN: Construct a rotation from a unit quaternion and its scalar part w.
 * RU: Построить поворот из единичного кватерниона со скалярной частью w. */
void set_quaternion(Matrix3DData &matrix, const Vector3DData &q)
{
    const double x = q.x, y = q.y, z = q.z, w = q.w;
    matrix.values[0] = coefficient(1 - 2 * (y * y + z * z));
    matrix.values[1] = coefficient(2 * (x * y + z * w));
    matrix.values[2] = coefficient(2 * (x * z - y * w));
    matrix.values[4] = coefficient(2 * (x * y - z * w));
    matrix.values[5] = coefficient(1 - 2 * (x * x + z * z));
    matrix.values[6] = coefficient(2 * (y * z + x * w));
    matrix.values[8] = coefficient(2 * (x * z + y * w));
    matrix.values[9] = coefficient(2 * (y * z - x * w));
    matrix.values[10] = coefficient(1 - 2 * (x * x + y * y));
}
}


/* EN/RU: See matrix3d_components.hpp. / См. matrix3d_components.hpp. */
Vector3DData matrix3d_raw_quaternion(const Matrix3DData &matrix)
{
    const Basis raw = {column(matrix, 0), column(matrix, 1), column(matrix, 2)};
    return quaternion(raw);
}


/* EN/RU: See matrix3d_components.hpp. / См. matrix3d_components.hpp. */
void matrix3d_decompose(const Matrix3DData &matrix, OrientationStyle style, Matrix3DComponents &out)
{
    out.position = matrix.position();
    const Basis basis = extract_basis(matrix, out.scale);
    out.rotation = style == EulerAngles ? euler(basis) : quaternion(basis);
    if (out.rotation.w < 0)
    {
        out.rotation.scale(-1);
        out.rotation.w = -out.rotation.w;
    }
    if (style == AxisAngle)
    {
        const double sine = out.rotation.normalize();
        out.rotation.w = 2 * std::atan2(sine, out.rotation.w);
    }
    narrow(out.rotation);
    narrow(out.scale);
}


/* EN/RU: See matrix3d_components.hpp. / См. matrix3d_components.hpp. */
bool matrix3d_recompose(Matrix3DData &matrix, OrientationStyle style, const Matrix3DComponents &parts)
{
    Matrix3DData result;
    if (style == EulerAngles)
    {
        set_euler(result, parts.rotation);
    }
    else
    {
        Vector3DData q = parts.rotation;
        if (style == AxisAngle)
        {
            const double half = q.w / 2;
            q.normalize();
            q.scale(std::sin(half));
            q.w = std::cos(half);
        }
        else
        {
            const double norm = q.dot(q) + q.w * q.w;
            if (!(std::fabs(norm - 1) <= UnitTolerance))
            {
                return false;
            }
            const double factor = 1 / std::sqrt(norm);
            q.scale(factor);
            q.w *= factor;
        }
        set_quaternion(result, q);
    }
    result.scale(parts.scale, true);
    result.set_position(parts.position);
    matrix = result;
    return true;
}
}
