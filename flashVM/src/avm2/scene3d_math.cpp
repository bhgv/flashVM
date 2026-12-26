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

/* EN: A local polygon is clipped before any perspective division.
 * RU: Локальный многоугольник отсекается до перспективного деления. */
struct ClipPoint
{
    double x, y;
};


/* EN: Validate a rectangle and optionally require positive area.
 * RU: Проверить прямоугольник и, если нужно, положительную площадь. */
bool valid_rect(const FVM_PathBounds &rect, bool positive)
{
    return valid(rect.x_min) && valid(rect.y_min) && valid(rect.x_max) &&
        valid(rect.y_max) && (positive ? rect.x_min < rect.x_max && rect.y_min < rect.y_max :
        rect.x_min <= rect.x_max && rect.y_min <= rect.y_max);
}


/* EN: Append without repeated consecutive vertices; reject inconsistent
 * numerical output instead of exceeding the fixed convex polygon capacity.
 * RU: Добавить без повторных соседних вершин; при неустойчивом результате
 * вернуть ошибку, а не превысить ёмкость выпуклого многоугольника. */
bool append_vertex(ClipPoint *points, unsigned int &count, const ClipPoint &point)
{
    if (!valid(point.x) || !valid(point.y))
    {
        return false;
    }
    if (count && points[count - 1].x == point.x && points[count - 1].y == point.y)
    {
        return true;
    }
    if (count == FVM_SCENE3D_CLIPPED_RECT_MAX_VERTICES)
    {
        return false;
    }
    points[count++] = point;
    return true;
}


/* EN: Do one Sutherland-Hodgman pass. Interpolate only strict sign changes;
 * normalize the two distances before adding them to avoid overflow.
 * RU: Один проход Сазерленда–Ходжмана. Интерполировать только строгую
 * смену знака; нормализовать расстояния до их сложения во избежание переполнения. */
bool clip_halfspace(const ClipPoint *input, unsigned int count, const double row[3],
                    ClipPoint *output, unsigned int &written)
{
    written = 0;
    for (unsigned int k = 0; k < 3; ++k)
    {
        if (!valid(row[k]))
        {
            return false;
        }
    }
    if (!count)
    {
        return true;
    }
    ClipPoint previous = input[count - 1];
    double a = evaluate(row, previous.x, previous.y);
    if (!valid(a))
    {
        return false;
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        const ClipPoint current = input[i];
        const double b = evaluate(row, current.x, current.y);
        if (!valid(b))
        {
            return false;
        }
        if ((a < 0 && b > 0) || (a > 0 && b < 0))
        {
            const double scale = std::fabs(a) > std::fabs(b) ? std::fabs(a) : std::fabs(b);
            const double left = std::fabs(a) / scale;
            const double right = std::fabs(b) / scale;
            const double t = left / (left + right);
            const ClipPoint crossing = {previous.x * (1 - t) + current.x * t,
                                        previous.y * (1 - t) + current.y * t};
            if (!append_vertex(output, written, crossing))
            {
                return false;
            }
        }
        if (b >= 0 && !append_vertex(output, written, current))
        {
            return false;
        }
        previous = current;
        a = b;
    }
    if (written > 1 && output[written - 1].x == output[0].x && output[written - 1].y == output[0].y)
    {
        --written;
    }
    return true;
}


/* EN: Accept only a roundoff-sized excursion beyond an already clipped edge.
 * Clamp that excursion so a raster consumer never receives an offscreen vertex.
 * RU: Допустить лишь погрешность округления за уже отсечённой границей.
 * Ограничить её, чтобы растеризатор не получил вершину вне viewport. */
bool clamp_edge(double &value, double lower, double upper)
{
    if (!valid(value))
    {
        return false;
    }
    const double limit = value < lower ? lower : upper;
    if (value >= lower && value <= upper)
    {
        return true;
    }
    const double magnitude = std::fabs(limit) > 1 ? std::fabs(limit) : 1;
    if (std::fabs(value - limit) > 4 * Roundoff * magnitude)
    {
        return false;
    }
    value = limit;
    return true;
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

/* EN/RU: See scene3d_math.hpp. / См. scene3d_math.hpp. */
FVM_Result scene3d_clip_rect(const FVM_Scene3DPlane &plane, const FVM_PathBounds &local,
                              const FVM_PathBounds &viewport, double near_depth,
                              FVM_Scene3DClippedRect &out)
{
    if (!valid(plane) || !valid_rect(local, false) || !valid_rect(viewport, true) ||
        !valid(near_depth) || near_depth <= 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* EN: Keep clipping inequalities linear in local x/y. The depth
     * denominator is positive after the first pass, before Stage clipping.
     * RU: Оставить неравенства линейными по локальным x/y. Знаменатель
     * положителен после первого прохода, до отсечения по сцене. */
    double rows[5][3];
    for (unsigned int i = 0; i < 3; ++i)
    {
        const double depth = plane.w[i] + plane.scaled_z[i];
        rows[0][i] = depth - (i == 2 ? near_depth : 0);
        rows[1][i] = plane.x_numerator[i] - viewport.x_min * depth;
        rows[2][i] = viewport.x_max * depth - plane.x_numerator[i];
        rows[3][i] = plane.y_numerator[i] - viewport.y_min * depth;
        rows[4][i] = viewport.y_max * depth - plane.y_numerator[i];
    }
    ClipPoint first[FVM_SCENE3D_CLIPPED_RECT_MAX_VERTICES];
    ClipPoint second[FVM_SCENE3D_CLIPPED_RECT_MAX_VERTICES];
    const ClipPoint corners[4] = {{local.x_min, local.y_min}, {local.x_max, local.y_min},
        {local.x_max, local.y_max}, {local.x_min, local.y_max}};
    unsigned int count = 0;
    for (unsigned int i = 0; i < 4; ++i)
    {
        if (!append_vertex(first, count, corners[i]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    if (count > 1 && first[count - 1].x == first[0].x && first[count - 1].y == first[0].y)
    {
        --count;
    }
    ClipPoint *input = first, *output = second;
    for (unsigned int i = 0; i < 5; ++i)
    {
        unsigned int written;
        if (!clip_halfspace(input, count, rows[i], output, written))
        {
            return FVM_INVALID_ARGUMENT;
        }
        count = written;
        ClipPoint *temporary = input;
        input = output;
        output = temporary;
    }

    /* EN: Recompute projected coordinates from actual clipped local points.
     * Reject unstable eye intersections, and publish only complete results.
     * RU: Пересчитать проекцию по отсечённым локальным точкам. Исключить
     * неустойчивые пересечения глаза; публиковать лишь полный результат. */
    FVM_Scene3DClippedRect result = {};
    result.count = count;
    for (unsigned int i = 0; i < count; ++i)
    {
        FVM_Scene3DClipVertex &vertex = result.vertices[i];
        vertex.local_x = input[i].x;
        vertex.local_y = input[i].y;
        const double z = evaluate(plane.scaled_z, vertex.local_x, vertex.local_y);
        const double w = evaluate(plane.w, vertex.local_x, vertex.local_y);
        vertex.depth = w + z;
        const double magnitude = std::fabs(w) + std::fabs(z) + near_depth;
        if (!valid(magnitude) || vertex.depth < near_depth - 4 * Roundoff * magnitude ||
            !plane_project(plane, vertex.local_x, vertex.local_y, vertex.stage_x, vertex.stage_y) ||
            !clamp_edge(vertex.stage_x, viewport.x_min, viewport.x_max) ||
            !clamp_edge(vertex.stage_y, viewport.y_min, viewport.y_max))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    out = result;
    return FVM_OK;
}

}
