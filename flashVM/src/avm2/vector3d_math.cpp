/* Copyright (c) 2026 bhgv
 * EN: Implement spatial Vector3D arithmetic independently of AVM2 object storage.
 * RU: Реализовать арифметику Vector3D независимо от хранения объектов AVM2.
 */
#include "vector3d_math.hpp"
#include <cmath>
#include <limits>

namespace fvm_avm2
{


/* EN/RU: See vector3d_math.hpp. / См. vector3d_math.hpp. */
double Vector3DData::dot(const Vector3DData &v) const
{
    return x * v.x + y * v.y + z * v.z;
}


/* EN/RU: See vector3d_math.hpp. / См. vector3d_math.hpp. */
Vector3DData Vector3DData::cross(const Vector3DData &v) const
{
    const Vector3DData result = {y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x, 1};
    return result;
}


/* EN/RU: See vector3d_math.hpp. / См. vector3d_math.hpp. */
Vector3DData Vector3DData::add(const Vector3DData &v) const
{
    const Vector3DData result = {x + v.x, y + v.y, z + v.z, 0};
    return result;
}


/* EN/RU: See vector3d_math.hpp. / См. vector3d_math.hpp. */
Vector3DData Vector3DData::subtract(const Vector3DData &v) const
{
    const Vector3DData result = {x - v.x, y - v.y, z - v.z, 0};
    return result;
}


/* EN/RU: See vector3d_math.hpp. / См. vector3d_math.hpp. */
double Vector3DData::length() const
{
    return std::sqrt(dot(*this));
}


/* EN/RU: See vector3d_math.hpp. / См. vector3d_math.hpp. */
double Vector3DData::angle(const Vector3DData &v) const
{
    const double denominator = length() * v.length();
    if (denominator == 0)
    {
        return std::numeric_limits<double>::quiet_NaN();
    }
    const double cosine = dot(v) / denominator;
    return std::acos(cosine > 1 ? 1 : cosine < -1 ? -1 : cosine);
}


/* EN/RU: See vector3d_math.hpp. / См. vector3d_math.hpp. */
void Vector3DData::scale(double factor)
{
    x *= factor;
    y *= factor;
    z *= factor;
}


/* EN/RU: See vector3d_math.hpp. / См. vector3d_math.hpp. */
double Vector3DData::normalize()
{
    const double magnitude = length();
    if (magnitude != 0)
    {
        scale(1 / magnitude);
    }
    return magnitude;
}


/* EN/RU: See vector3d_math.hpp. / См. vector3d_math.hpp. */
void Vector3DData::project()
{
    x /= w;
    y /= w;
    z /= w;
}


/* EN/RU: See vector3d_math.hpp. / См. vector3d_math.hpp. */
bool Vector3DData::equals(const Vector3DData &v, bool all) const
{
    return x == v.x && y == v.y && z == v.z && (!all || w == v.w);
}


/* EN/RU: See vector3d_math.hpp. / См. vector3d_math.hpp. */
bool Vector3DData::near_equals(const Vector3DData &v, double tolerance, bool all) const
{
    /* EN: The Player's asymmetric fourth test is observable when the operands are swapped.
     * RU: Асимметрия четвёртой проверки проигрывателя видна при перестановке операндов. */
    return std::fabs(x - v.x) < tolerance && std::fabs(y - v.y) < tolerance &&
        std::fabs(z - v.z) < tolerance && (!all || std::fabs(v.w) < tolerance);
}
}
