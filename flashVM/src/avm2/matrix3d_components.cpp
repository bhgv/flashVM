/* Copyright (c) 2026 bhgv
 * EN: Extract a right-handed basis and convert between affine Matrix3D orientation styles.
 * RU: Восстанавливать правый базис и преобразовывать формы ориентации аффинной Matrix3D.
 */
#include "matrix3d_components.hpp"
#include "../core/scene_numeric.hpp"
#include <cmath>
#include <cstring>
#include <limits>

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

namespace
{
const double DegreesPerRadian = 180.0 / 3.1415926535897932384626433832795;


/* EN: Normalize an angle without narrowing the input to binary32.
 * RU: Нормировать угол без предварительного сужения до binary32. */
double normalized_degrees(double value)
{
    const double turn = std::fmod(value, 360.0);
    return turn > 180.0 ? turn - 360.0 : turn < -180.0 ? turn + 360.0 : turn;
}


/* EN: Construct the double-precision rotation frame Rz * Ry * Rx.
 * RU: Построить базис поворота Rz * Ry * Rx с двойной точностью. */
Basis rotation_frame(const SpatialBasisState &state)
{
    const double x = state.rotation[0] / DegreesPerRadian;
    const double y = state.rotation[1] / DegreesPerRadian;
    const double z = state.rotation[2] / DegreesPerRadian;
    const double cx = std::cos(x), sx = std::sin(x);
    const double cy = std::cos(y), sy = std::sin(y);
    const double cz = std::cos(z), sz = std::sin(z);
    const Basis frame = {
        {cy * cz, cy * sz, -sy, 0},
        {cz * sy * sx - sz * cx, sz * sy * sx + cz * cx, cy * sx, 0},
        {cz * sy * cx + sz * sx, sz * sy * cx - cz * sx, cy * cx, 0}
    };
    return frame;
}


/* EN: Rotate one local direction and stage its scaled binary32 coefficients.
 * Never overwrite the homogeneous component of the column.
 * RU: Повернуть локальное направление и подготовить масштабированные
 * коэффициенты binary32. Не перезаписывать однородную компоненту столбца. */
bool write_column(Matrix3DData &matrix, const SpatialBasisState &state,
                  const Basis &frame, unsigned int axis)
{
    const Vector3DData &d = state.direction[axis];
    const double k = state.scale[axis];
    const double values[] = {
        k * (frame.x.x * d.x + frame.y.x * d.y + frame.z.x * d.z),
        k * (frame.x.y * d.x + frame.y.y * d.y + frame.z.y * d.z),
        k * (frame.x.z * d.x + frame.y.z * d.y + frame.z.z * d.z)
    };
    for (unsigned int row = 0; row < 3; ++row)
    {
        if (!(std::fabs(values[row]) <= std::numeric_limits<float>::max()))
        {
            return false;
        }
        matrix.values[axis * FVM_MATRIX3D_ORDER + row] = static_cast<float>(values[row]);
    }
    return true;
}
}


/* EN/RU: See matrix3d_components.hpp. / См. matrix3d_components.hpp. */
void spatial_basis_extract(const Matrix3DData &matrix, SpatialBasisState &out)
{
    Vector3DData signed_projection;
    const Basis frame = extract_basis(matrix, signed_projection);
    const Vector3DData angles = euler(frame);
    out.rotation[0] = angles.x * DegreesPerRadian;
    out.rotation[1] = angles.y * DegreesPerRadian;
    out.rotation[2] = angles.z * DegreesPerRadian;
    for (unsigned int axis = 0; axis < 3; ++axis)
    {
        const Vector3DData original = column(matrix, axis);
        const double magnitude = original.length();
        const double signed_length = axis == 2 && signed_projection.z < 0 ?
            -magnitude : magnitude;
        out.scale[axis] = signed_length;
        if (magnitude > 0)
        {
            const Vector3DData direction = {
                original.dot(frame.x) / signed_length,
                original.dot(frame.y) / signed_length,
                original.dot(frame.z) / signed_length, 0
            };
            out.direction[axis] = direction;
        }
        else
        {
            const Vector3DData direction = {axis == 0 ? 1.0 : 0.0,
                axis == 1 ? 1.0 : 0.0, axis == 2 ? 1.0 : 0.0, 0};
            out.direction[axis] = direction;
        }
    }
    out.valid = true;
}


/* EN/RU: See matrix3d_components.hpp. / См. matrix3d_components.hpp. */
bool spatial_basis_edit(Matrix3DData &matrix, SpatialBasisState &basis,
                        bool rotation, unsigned int axis, double value)
{
    if (axis >= 3 || !(std::fabs(value) <= std::numeric_limits<double>::max()) ||
        (!rotation && !(std::fabs(value) <= std::numeric_limits<float>::max())))
    {
        return false;
    }
    if (!basis.valid)
    {
        spatial_basis_extract(matrix, basis);
    }
    if (rotation)
    {
        const double angle = normalized_degrees(value);
        if (basis.rotation[axis] == angle)
        {
            return true;
        }
        basis.rotation[axis] = angle;
        const Basis frame = rotation_frame(basis);
        for (unsigned int i = 0; i < 3; ++i)
        {
            if (!write_column(matrix, basis, frame, i))
            {
                return false;
            }
        }
        return true;
    }

    const double scale = static_cast<float>(value);
    const double previous = basis.scale[axis];
    basis.scale[axis] = scale;
    if (previous == scale)
    {
        return true;
    }
    /* EN: Reuse the retained direction, even if a small previous scale rounded
     * some coefficients to zero. The other columns remain bit-identical.
     * RU: Использовать сохранённое направление, даже если малый прежний
     * масштаб округлил часть коэффициентов в ноль. Другие столбцы неизменны. */
    return write_column(matrix, basis, rotation_frame(basis), axis);
}


/* EN/RU: See matrix3d_components.hpp. / См. matrix3d_components.hpp. */
bool spatial_basis_same_linear(const Matrix3DData &matrix, const float *values)
{
    for (unsigned int axis = 0; axis < 3; ++axis)
    {
        const unsigned int offset = axis * FVM_MATRIX3D_ORDER;
        if (std::memcmp(matrix.values + offset, values + offset, 3 * sizeof(float)) != 0)
        {
            return false;
        }
    }
    return true;
}
}
