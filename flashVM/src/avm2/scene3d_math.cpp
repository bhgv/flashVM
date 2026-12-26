/* Copyright (c) 2026 bhgv
 * EN: Share camera projection and inverse plane coordinates between display queries and input.
 * RU: Разделить проекцию камеры и обратный расчёт координат плоскости между сценой и вводом.
 */
#include "scene3d_math.hpp"
#include "../core/scene_numeric.hpp"
#include <cmath>
#include <limits>

namespace fvm_avm2
{
namespace
{
const double Roundoff = 16 * std::numeric_limits<double>::epsilon(); /* EN: Relative cancellation allowance. / RU: Относительный допуск потери точности. */


/* EN: Accept finite signed pixel coordinates and matrix coefficients.
 * RU: Принимать конечные координаты пикселей и коэффициенты обоих знаков. */
bool valid(double value)
{
    return std::fabs(value) <= std::numeric_limits<double>::max();
}


/* EN: Validate all entries before a relative transform can escape to script.
 * RU: Проверить все компоненты перед передачей относительного преобразования в скрипт. */
bool valid(const Matrix3DData &matrix)
{
    for (unsigned int i = 0; i < FVM_MATRIX3D_ELEMENTS; ++i)
    {
        if (!valid(matrix.values[i]))
        {
            return false;
        }
    }
    return true;
}


/* EN: Validate the centered camera before any division by the focal length.
 * RU: Проверить параметры камеры до деления на фокусное расстояние. */
bool valid(const Scene3DCamera &camera)
{
    return valid(camera.x) && valid(camera.y) && valid(camera.focal) && camera.focal > 0;
}


/* EN: Test the signed distance from the eye. Reject cancellation at the eye plane,
 * including back-projected rays which meet an edge-on plane only at the camera.
 * RU: Проверить знаковое расстояние от глаза. Исключить потерю точности у плоскости
 * глаза, включая обратные лучи, пересекающие повёрнутую ребром плоскость лишь в камере. */
bool visible(double scaled_z, double w)
{
    const double depth = w + scaled_z;
    return valid(depth) && depth > Roundoff * (std::fabs(w) + std::fabs(scaled_z));
}


/* EN: Express a homogeneous matrix column in coordinates centered at the camera's eye.
 * RU: Выразить однородный столбец матрицы в координатах с началом в глазу камеры. */
Vector3DData eye_column(const float *column, const Scene3DCamera &camera)
{
    const Vector3DData result = {
        column[0] - camera.x * column[3],
        column[1] - camera.y * column[3],
        column[2] + camera.focal * column[3], 0
    };
    return result;
}


/* EN: Reject a plane through the eye before solving for any particular pixel. At a 90 degree
 * turn, a tiny residual cosine otherwise makes off-axis rays appear to meet just in front of the eye.
 * RU: Исключить плоскость через глаз до решения для заданного пикселя. Остаток косинуса при
 * повороте на 90 градусов иначе даёт мнимое пересечение боковых лучей прямо перед глазом. */
bool projects_area(const Matrix3DData &world, const Scene3DCamera &camera)
{
    const Vector3DData a = eye_column(world.values, camera);
    const Vector3DData b = eye_column(world.values + 4, camera);
    const Vector3DData origin = eye_column(world.values + 12, camera);
    const Vector3DData normal = a.cross(b);
    const double separation = normal.dot(origin);
    const double normal_scale = std::fabs(normal.x) + std::fabs(normal.y) + std::fabs(normal.z);
    const double offset_scale = std::fabs(origin.x) + std::fabs(origin.y) + std::fabs(origin.z);
    return valid(separation) && std::fabs(separation) > Roundoff * normal_scale * offset_scale;
}


/* EN: Substitute a Stage pixel in the perspective equations. The remaining unknowns
 * are local x and y. This reduction works even if the transformation collapses local z.
 * RU: Подставить пиксель сцены в уравнения перспективы. Неизвестными останутся локальные
 * x и y. Такое сокращение работает даже при вырожденном преобразовании оси z. */
FVM_Affine plane_equations(const Matrix3DData &world, const Scene3DCamera &camera, double x, double y)
{
    const double dx = (camera.x - x) / camera.focal;
    const double dy = (camera.y - y) / camera.focal;
    const float *m = world.values;
    const FVM_Affine equations = {
        m[0] - x * m[3] + dx * m[2], m[1] - y * m[3] + dy * m[2],
        m[4] - x * m[7] + dx * m[6], m[5] - y * m[7] + dy * m[6],
        m[12] - x * m[15] + dx * m[14], m[13] - y * m[15] + dy * m[14]
    };
    return equations;
}


/* EN: Compare the determinant to the squared coefficient scale. This preserves
 * uniformly small displays while rejecting numerical remnants of an edge-on plane.
 * RU: Сравнить определитель с квадратом масштаба коэффициентов. Так сохраняются
 * равномерно уменьшенные объекты и отбрасываются погрешности плоскости, видимой с ребра. */
bool normalize(FVM_Affine &matrix)
{
    const double magnitude = std::fabs(matrix.xx) + std::fabs(matrix.yx) +
        std::fabs(matrix.xy) + std::fabs(matrix.yy);
    if (!valid(magnitude) || magnitude == 0)
    {
        return false;
    }
    matrix.xx /= magnitude;
    matrix.xy /= magnitude;
    matrix.yx /= magnitude;
    matrix.yy /= magnitude;
    matrix.x0 /= magnitude;
    matrix.y0 /= magnitude;
    return std::fabs(matrix.xx * matrix.yy - matrix.xy * matrix.yx) > Roundoff;
}
/* EN: Evaluate one prepared row in local plane pixels.
 * RU: Вычислить одну подготовленную строку в пикселях локальной плоскости. */
double evaluate(const double row[3], double x, double y)
{
    return row[0] * x + row[1] * y + row[2];
}


/* EN: Reject corrupt/nonfinite prepared data before any projection.
 * A valid object must be produced by scene3d_prepare_plane.
 * RU: Исключить повреждённые/нечисловые данные до проекции.
 * Корректный объект создаётся через scene3d_prepare_plane. */
bool valid(const FVM_Scene3DPlane &plane)
{
    for (unsigned int i = 0; i < 3; ++i)
    {
        if (!valid(plane.x_numerator[i]) || !valid(plane.y_numerator[i]) ||
            !valid(plane.scaled_z[i]) || !valid(plane.w[i]))
        {
            return false;
        }
    }
    return true;
}


/* EN: Keep Z/focal and W separate until the visibility test, so cancellation
 * at the eye is not mistaken for a finite projected point.
 * RU: Сохранять Z/фокус и W раздельно до проверки видимости, чтобы потеря
 * точности у глаза не считалась конечной спроецированной точкой. */
bool plane_project(const FVM_Scene3DPlane &plane, double x, double y, double &px, double &py)
{
    const double z = evaluate(plane.scaled_z, x, y);
    const double w = evaluate(plane.w, x, y);
    if (!visible(z, w))
    {
        return false;
    }
    const double depth = z + w;
    const double sx = evaluate(plane.x_numerator, x, y) / depth;
    const double sy = evaluate(plane.y_numerator, x, y) / depth;
    if (!valid(sx) || !valid(sy))
    {
        return false;
    }
    px = sx;
    py = sy;
    return true;
}


/* EN: Substitute a Stage pixel in the prepared perspective equations.
 * RU: Подставить пиксель сцены в подготовленные уравнения перспективы. */
FVM_Affine plane_equations(const FVM_Scene3DPlane &plane, double x, double y)
{
    double ex[3], ey[3];
    for (unsigned int i = 0; i < 3; ++i)
    {
        const double depth = plane.w[i] + plane.scaled_z[i];
        ex[i] = plane.x_numerator[i] - x * depth;
        ey[i] = plane.y_numerator[i] - y * depth;
    }
    const FVM_Affine equations = {ex[0], ey[0], ex[1], ey[1], ex[2], ey[2]};
    return equations;
}
}


/* EN/RU: See scene3d_math.hpp. / См. scene3d_math.hpp. */
Matrix3DData scene3d_affine(const FVM_Affine &local)
{
    Matrix3DData matrix;
    matrix.values[0] = fvm_scene_detail::coefficient(local.xx);
    matrix.values[1] = fvm_scene_detail::coefficient(local.yx);
    matrix.values[4] = fvm_scene_detail::coefficient(local.xy);
    matrix.values[5] = fvm_scene_detail::coefficient(local.yy);
    matrix.values[12] = fvm_scene_detail::coefficient(local.x0);
    matrix.values[13] = fvm_scene_detail::coefficient(local.y0);
    return matrix;
}


/* EN/RU: See scene3d_math.hpp. / См. scene3d_math.hpp. */
Matrix3DData scene3d_world(const Matrix3DData &parent, const Matrix3DData &local)
{
    Matrix3DData result = local;
    result.compose(parent, false);
    return result;
}


/* EN/RU: See scene3d_math.hpp. / См. scene3d_math.hpp. */
bool scene3d_relative(const Matrix3DData &world, const Matrix3DData &target, Matrix3DData &out)
{
    Matrix3DData inverse = target;
    if (!valid(world) || !valid(target) || !inverse.invert())
    {
        return false;
    }
    const Matrix3DData relative = scene3d_world(inverse, world);
    if (!valid(relative))
    {
        return false;
    }
    out = relative;
    return true;
}


/* EN/RU: See scene3d_math.hpp. / См. scene3d_math.hpp. */
bool scene3d_project(const Matrix3DData &world, const Scene3DCamera &camera,
                     const Vector3DData &local, double &x, double &y)
{
    if (&x == &y || !valid(camera))
    {
        return false;
    }
    const Vector3DData point = world.transform(local, false, true);
    const double scaled_z = point.z / camera.focal;
    if (!visible(scaled_z, point.w))
    {
        return false;
    }
    const double depth = point.w + scaled_z;
    const double px = (point.x + camera.x * scaled_z) / depth;
    const double py = (point.y + camera.y * scaled_z) / depth;
    if (!valid(px) || !valid(py))
    {
        return false;
    }
    x = px;
    y = py;
    return true;
}


/* EN/RU: See scene3d_math.hpp. / См. scene3d_math.hpp. */
bool scene3d_unproject(const Matrix3DData &world, const Scene3DCamera &camera,
                       double x, double y, Vector3DData &local)
{
    if (!valid(camera) || !valid(x) || !valid(y) || !projects_area(world, camera))
    {
        return false;
    }
    FVM_Affine equations = plane_equations(world, camera, x, y);
    Vector3DData point = {0, 0, 0, 0};
    if (!normalize(equations) ||
        fvm_affine_inverse_point(&equations, FVM_AFFINE_POINT, 0, 0, &point.x, &point.y) != FVM_OK)
    {
        return false;
    }
    const Vector3DData mapped = world.transform(point, false, true);
    if (!valid(mapped.x) || !valid(mapped.y) || !visible(mapped.z / camera.focal, mapped.w))
    {
        return false;
    }
    local = point;
    return true;
}

/* EN/RU: See scene3d_math.hpp. / См. scene3d_math.hpp. */
bool scene3d_prepare_plane(const Matrix3DData &world, const Scene3DCamera &camera,
                           FVM_Scene3DPlane &out, bool require_area)
{
    if (!valid(world) || !valid(camera) || (require_area && !projects_area(world, camera)))
    {
        return false;
    }
    FVM_Scene3DPlane plane;
    const unsigned int offsets[3] = {0, 4, 12};
    for (unsigned int i = 0; i < 3; ++i)
    {
        const float *column = world.values + offsets[i];
        plane.scaled_z[i] = column[2] / camera.focal;
        plane.w[i] = column[3];
        plane.x_numerator[i] = column[0] + camera.x * plane.scaled_z[i];
        plane.y_numerator[i] = column[1] + camera.y * plane.scaled_z[i];
        if (!valid(plane.w[i] + plane.scaled_z[i]))
        {
            return false;
        }
    }
    if (!valid(plane))
    {
        return false;
    }
    out = plane;
    return true;
}


/* EN/RU: See scene3d_math.hpp. / См. scene3d_math.hpp. */
bool scene3d_plane_project(const FVM_Scene3DPlane &plane, double x, double y,
                           double &out_x, double &out_y)
{
    if (&out_x == &out_y || !valid(plane) || !valid(x) || !valid(y))
    {
        return false;
    }
    return plane_project(plane, x, y, out_x, out_y);
}


/* EN/RU: See scene3d_math.hpp. / См. scene3d_math.hpp. */
bool scene3d_plane_unproject(const FVM_Scene3DPlane &plane, double x, double y,
                             double &out_x, double &out_y)
{
    if (&out_x == &out_y || !valid(plane) || !valid(x) || !valid(y))
    {
        return false;
    }
    FVM_Affine equations = plane_equations(plane, x, y);
    double lx, ly;
    if (!normalize(equations) ||
        fvm_affine_inverse_point(&equations, FVM_AFFINE_POINT, 0, 0, &lx, &ly) != FVM_OK)
    {
        return false;
    }
    double sx, sy;
    if (!plane_project(plane, lx, ly, sx, sy))
    {
        return false;
    }
    out_x = lx;
    out_y = ly;
    return true;
}


/* EN/RU: See scene3d_math.hpp. / См. scene3d_math.hpp. */
FVM_Result scene3d_plane_bounds(const FVM_Scene3DPlane &plane, const FVM_PathBounds &local,
                                FVM_PathBounds &out)
{
    if (!valid(plane) || !valid(local.x_min) || !valid(local.y_min) ||
        !valid(local.x_max) || !valid(local.y_max) ||
        local.x_min > local.x_max || local.y_min > local.y_max)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const double x[4] = {local.x_min, local.x_max, local.x_max, local.x_min};
    const double y[4] = {local.y_min, local.y_min, local.y_max, local.y_max};
    bool behind = true, wholly_visible = true;
    FVM_PathBounds bounds = {0, 0, 0, 0};
    for (unsigned int i = 0; i < 4; ++i)
    {
        const double z = evaluate(plane.scaled_z, x[i], y[i]);
        const double w = evaluate(plane.w, x[i], y[i]);
        const double depth = z + w;
        if (!valid(depth))
        {
            return FVM_INVALID_ARGUMENT;
        }
        behind = behind && depth <= 0;
        double px, py;
        if (!plane_project(plane, x[i], y[i], px, py))
        {
            wholly_visible = false;
            continue;
        }
        if (i == 0)
        {
            bounds.x_min = bounds.x_max = px;
            bounds.y_min = bounds.y_max = py;
        }
        else
        {
            if (px < bounds.x_min)
            {
                bounds.x_min = px;
            }
            if (px > bounds.x_max)
            {
                bounds.x_max = px;
            }
            if (py < bounds.y_min)
            {
                bounds.y_min = py;
            }
            if (py > bounds.y_max)
            {
                bounds.y_max = py;
            }
        }
    }
    if (behind)
    {
        return FVM_NOT_FOUND;
    }
    if (!wholly_visible)
    {
        return FVM_INVALID_ARGUMENT;
    }
    out = bounds;
    return FVM_OK;
}
}
