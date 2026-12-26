/* Copyright (c) 2026 bhgv
 * EN: Project filled vector contours; clip in the local homogeneous plane.
 * RU: Проецировать контуры заливки; отсекать в локальной однородной плоскости.
 */
#include "scene3d_math.hpp"
#include "../details/vector.hpp"
#include <cmath>
#include <limits>
#include <new>

namespace fvm_avm2
{
namespace
{
const double Roundoff = 64 * std::numeric_limits<double>::epsilon();
const double PathLimit = 1000000.0;
const unsigned int MaxDepth = 20;


struct Point
{
    double x, y;
};
typedef fvm_detail::vector<Point> Contour;


/* EN: Count subdivision and contour work against one caller-owned budget.
 * RU: Учитывать работу разбиения и контуров в одном бюджете вызова. */
struct Work
{
    unsigned long left;

    explicit Work(unsigned long count) : left(count) {}

    bool take()
    {
        if (!left)
        {
            return false;
        }
        --left;
        return true;
    }
};


/* EN: Own the output until the full path can be published.
 * RU: Владеть выходом до публикации полного пути. */
struct PathOwner
{
    FVM_Path *path;

    PathOwner() : path(0) {}
    ~PathOwner()
    {
        fvm_path_destroy(path);
    }

private:
    PathOwner(const PathOwner &);
    PathOwner &operator=(const PathOwner &);
};


/* EN: Check finite numbers without C99 isfinite.
 * RU: Проверить конечность без C99 isfinite. */
bool finite(double value)
{
    return std::fabs(value) <= std::numeric_limits<double>::max();
}


/* EN: Evaluate a local affine row; homogeneous division happens only later.
 * RU: Вычислить локальную affine-строку; однородное деление — только позже. */
double evaluate(const double row[3], const Point &point)
{
    return row[0] * point.x + row[1] * point.y + row[2];
}


/* EN: Continuous convex interpolation in local coordinates.
 * RU: Непрерывная выпуклая интерполяция локальных координат. */
Point interpolate(const Point &a, const Point &b, double t)
{
    const Point result = {a.x * (1 - t) + b.x * t, a.y * (1 - t) + b.y * t};
    return result;
}


/* EN: Avoid repeated consecutive vertices while charging all generated work.
 * RU: Не повторять соседние вершины, учитывая всю работу генерации. */
FVM_Result append(Contour &points, const Point &point, Work &work)
{
    if (!work.take())
    {
        return FVM_UNSUPPORTED;
    }
    if (!finite(point.x) || !finite(point.y))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (points.empty() || points.back().x != point.x || points.back().y != point.y)
    {
        points.push_back(point);
    }
    return FVM_OK;
}


struct Projection
{
    FVM_Scene3DPlane plane;
    double rows[5][3];
    FVM_PathBounds viewport;
    double near_depth, tolerance;
    double max_x, max_y;
};


/* EN: Set the five local halfspaces used by clipping. The viewport limits
 * also bound the projected chord deviations used for curve subdivision.
 * RU: Задать пять локальных полуплоскостей отсечения. Границы viewport
 * ограничивают отклонения проекции хорды при разбиении кривых. */
bool prepare(const FVM_Scene3DPlane &plane, const FVM_PathBounds &viewport, double near_depth,
             double tolerance, Projection &projection)
{
    if (!finite(near_depth) || near_depth <= 0 || !finite(tolerance) || tolerance <= 0 ||
        !(viewport.x_min >= -PathLimit && viewport.x_max <= PathLimit &&
          viewport.y_min >= -PathLimit && viewport.y_max <= PathLimit &&
          viewport.x_min < viewport.x_max && viewport.y_min < viewport.y_max))
    {
        return false;
    }
    projection.plane = plane;
    projection.viewport = viewport;
    projection.near_depth = near_depth;
    projection.tolerance = tolerance;
    projection.max_x = std::fabs(viewport.x_min) > std::fabs(viewport.x_max) ?
        std::fabs(viewport.x_min) : std::fabs(viewport.x_max);
    projection.max_y = std::fabs(viewport.y_min) > std::fabs(viewport.y_max) ?
        std::fabs(viewport.y_min) : std::fabs(viewport.y_max);
    for (unsigned int i = 0; i < 3; ++i)
    {
        const double depth = plane.w[i] + plane.scaled_z[i];
        projection.rows[0][i] = depth - (i == 2 ? near_depth : 0);
        projection.rows[1][i] = plane.x_numerator[i] - viewport.x_min * depth;
        projection.rows[2][i] = viewport.x_max * depth - plane.x_numerator[i];
        projection.rows[3][i] = plane.y_numerator[i] - viewport.y_min * depth;
        projection.rows[4][i] = viewport.y_max * depth - plane.y_numerator[i];
        for (unsigned int row = 0; row < 5; ++row)
        {
            if (!finite(projection.rows[row][i]))
            {
                return false;
            }
        }
    }
    return true;
}


/* EN: Use the control hull for exact out-of-halfspace rejection and a
 * conservative numerator/depth bound for the projected chord deviation.
 * Replacing a wholly outside curve by its chord cannot create an inside edge.
 * RU: Использовать оболочку контрольных точек для точного исключения
 * полуплоскостью и консервативную оценку отклонения хорды по числителю
 * и глубине. Хорда целиком внешней кривой не создаёт внутреннего ребра. */
FVM_Result flatness(const Projection &p, const Point *control, unsigned int degree, bool &flat)
{
    for (unsigned int row = 0; row < 5; ++row)
    {
        bool outside = true;
        for (unsigned int i = 0; i <= degree; ++i)
        {
            const double value = evaluate(p.rows[row], control[i]);
            if (!finite(value))
            {
                return FVM_INVALID_ARGUMENT;
            }
            outside = outside && value < 0;
        }
        if (outside)
        {
            flat = true;
            return FVM_OK;
        }
    }
    double depth = std::numeric_limits<double>::max();
    for (unsigned int i = 0; i <= degree; ++i)
    {
        const double value = evaluate(p.plane.w, control[i]) + evaluate(p.plane.scaled_z, control[i]);
        if (!finite(value))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (value < depth)
        {
            depth = value;
        }
    }
    if (depth < p.near_depth)
    {
        depth = p.near_depth;
    }
    flat = true;
    for (unsigned int i = 1; i < degree; ++i)
    {
        const Point chord = interpolate(control[0], control[degree], static_cast<double>(i) / degree);
        const double dx = control[i].x - chord.x;
        const double dy = control[i].y - chord.y;
        const double dz = p.rows[0][0] * dx + p.rows[0][1] * dy;
        const double ex = p.plane.x_numerator[0] * dx + p.plane.x_numerator[1] * dy;
        const double ey = p.plane.y_numerator[0] * dx + p.plane.y_numerator[1] * dy;
        const double error_x = (std::fabs(ex) + p.max_x * std::fabs(dz)) / depth;
        const double error_y = (std::fabs(ey) + p.max_y * std::fabs(dz)) / depth;
        if (!finite(error_x) || !finite(error_y) || !finite(dz))
        {
            return FVM_INVALID_ARGUMENT;
        }
        flat = flat && error_x <= p.tolerance && error_y <= p.tolerance &&
            std::fabs(dz) <= depth * 0.125;
    }
    return FVM_OK;
}


/* EN: Split at t=1/2 by de Casteljau; keep local contour vertices until
 * near/viewport clipping. Exhausted precision/work is not a partial success.
 * RU: Разделить при t=1/2 по де Кастельжо; хранить локальные вершины до
 * отсечения near/viewport. Исчерпание точности/работы не частичный успех. */
FVM_Result flatten(const Projection &p, const Point *control, unsigned int degree,
                    unsigned int depth, Contour &contour, Work &work)
{
    if (!work.take())
    {
        return FVM_UNSUPPORTED;
    }
    bool flat = false;
    const FVM_Result status = flatness(p, control, degree, flat);
    if (status != FVM_OK)
    {
        return status;
    }
    if (flat)
    {
        return append(contour, control[degree], work);
    }
    if (depth >= MaxDepth)
    {
        return FVM_UNSUPPORTED;
    }
    Point temporary[4], left[4], right[4];
    for (unsigned int i = 0; i <= degree; ++i)
    {
        temporary[i] = control[i];
    }
    left[0] = temporary[0];
    right[degree] = temporary[degree];
    for (unsigned int level = 1; level <= degree; ++level)
    {
        for (unsigned int i = 0; i <= degree - level; ++i)
        {
            temporary[i] = interpolate(temporary[i], temporary[i + 1], 0.5);
        }
        left[level] = temporary[0];
        right[degree - level] = temporary[degree - level];
    }
    const FVM_Result first = flatten(p, left, degree, depth + 1, contour, work);
    return first == FVM_OK ? flatten(p, right, degree, depth + 1, contour, work) : first;
}


/* EN: Clip each closed local contour against one halfspace, retaining its
 * winding and boundaries. Normalize distances before interpolating signs.
 * RU: Отсечь замкнутый локальный контур одной полуплоскостью, сохраняя
 * обход и границы. Нормировать расстояния перед интерполяцией знаков. */
FVM_Result clip(const Contour &input, const double row[3], Contour &output, Work &work)
{
    output.clear();
    if (input.empty())
    {
        return FVM_OK;
    }
    Point previous = input.back();
    double a = evaluate(row, previous);
    if (!finite(a))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < input.size(); ++i)
    {
        if (!work.take())
        {
            return FVM_UNSUPPORTED;
        }
        const Point current = input[i];
        const double b = evaluate(row, current);
        if (!finite(b))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Result result = FVM_OK;
        if ((a < 0 && b > 0) || (a > 0 && b < 0))
        {
            const double magnitude = std::fabs(a) > std::fabs(b) ? std::fabs(a) : std::fabs(b);
            const double left = std::fabs(a) / magnitude;
            const double right = std::fabs(b) / magnitude;
            result = append(output, interpolate(previous, current, left / (left + right)), work);
        }
        if (result == FVM_OK && b >= 0)
        {
            result = append(output, current, work);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        previous = current;
        a = b;
    }
    if (output.size() > 1 && output.back().x == output[0].x && output.back().y == output[0].y)
    {
        output.pop_back();
    }
    return FVM_OK;
}


/* EN: Permit only roundoff at clipped edges; never emit off-viewport points.
 * RU: Разрешить только округление на краях; не выдавать точки вне viewport. */
bool clamp(double &value, double lower, double upper)
{
    if (!finite(value))
    {
        return false;
    }
    if (value >= lower && value <= upper)
    {
        return true;
    }
    const double limit = value < lower ? lower : upper;
    const double magnitude = std::fabs(limit) > 1 ? std::fabs(limit) : 1;
    if (std::fabs(value - limit) > Roundoff * magnitude)
    {
        return false;
    }
    value = limit;
    return true;
}


/* EN: Project only after clipping; preserve the caller's fill convention.
 * RU: Проецировать лишь после отсечения; сохранить правило заливки вызывающего. */
FVM_Result publish_contour(const Projection &p, Contour &contour, FVM_Path *path, Work &work)
{
    if (contour.size() > 1 && contour.back().x == contour[0].x && contour.back().y == contour[0].y)
    {
        contour.pop_back();
    }
    if (contour.size() < 3)
    {
        contour.clear();
        return FVM_OK;
    }
    Contour temporary;
    Contour *input = &contour, *output = &temporary;
    for (unsigned int i = 0; i < 5; ++i)
    {
        const FVM_Result result = clip(*input, p.rows[i], *output, work);
        if (result != FVM_OK)
        {
            return result;
        }
        Contour *swap = input;
        input = output;
        output = swap;
        if (input->size() < 3)
        {
            contour.clear();
            return FVM_OK;
        }
    }
    for (size_t i = 0; i < input->size(); ++i)
    {
        if (!work.take())
        {
            return FVM_UNSUPPORTED;
        }
        const Point &point = (*input)[i];
        const double w = evaluate(p.plane.w, point), z = evaluate(p.plane.scaled_z, point);
        const double depth = w + z, magnitude = std::fabs(w) + std::fabs(z) + p.near_depth;
        double x, y;
        if (!finite(magnitude) || depth < p.near_depth - Roundoff * magnitude ||
            !scene3d_plane_project(p.plane, point.x, point.y, x, y) ||
            !clamp(x, p.viewport.x_min, p.viewport.x_max) ||
            !clamp(y, p.viewport.y_min, p.viewport.y_max))
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_PathCommand command = {};
        command.verb = i ? FVM_PATH_LINE : FVM_PATH_MOVE;
        command.x[0] = x;
        command.y[0] = y;
        const FVM_Result result = fvm_path_add(path, &command);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_PathCommand close = {};
    close.verb = FVM_PATH_CLOSE;
    contour.clear();
    return fvm_path_add(path, &close);
}
}


/* EN/RU: See scene3d_math.hpp. / См. scene3d_math.hpp. */
FVM_Result scene3d_project_fill_path(const FVM_Scene3DPlane &plane, const FVM_Path &local,
                                     const FVM_PathBounds &viewport, double near_depth,
                                     double tolerance, unsigned long max_work, FVM_Path **out)
try
{
    Projection projection;
    if (!out || !max_work || max_work > FVM_SCENE3D_PROJECTED_PATH_MAX_WORK ||
        !prepare(plane, viewport, near_depth, tolerance, projection))
    {
        return FVM_INVALID_ARGUMENT;
    }
    PathOwner destination;
    FVM_Result result = fvm_path_create(&destination.path);
    if (result != FVM_OK)
    {
        return result;
    }
    Contour contour;
    Point current = {0, 0}, start = {0, 0};
    bool has_current = false;
    Work work(max_work);
    const size_t count = fvm_path_count(&local);
    for (size_t i = 0; i < count; ++i)
    {
        if (!work.take())
        {
            return FVM_UNSUPPORTED;
        }
        FVM_PathCommand command;
        result = fvm_path_get(&local, i, &command);
        if (result != FVM_OK)
        {
            return result;
        }
        if (command.verb == FVM_PATH_MOVE || command.verb == FVM_PATH_CLOSE)
        {
            result = publish_contour(projection, contour, destination.path, work);
            if (result != FVM_OK)
            {
                return result;
            }
            if (command.verb == FVM_PATH_CLOSE)
            {
                current = start;
                continue;
            }
            current.x = start.x = command.x[0];
            current.y = start.y = command.y[0];
            has_current = true;
            result = append(contour, current, work);
        }
        else
        {
            if (!has_current || !(command.verb == FVM_PATH_LINE || command.verb == FVM_PATH_QUADRATIC ||
                                  command.verb == FVM_PATH_CUBIC))
            {
                return FVM_INVALID_ARGUMENT;
            }
            if (contour.empty())
            {
                result = append(contour, current, work);
                if (result != FVM_OK)
                {
                    return result;
                }
            }
            const unsigned int degree = command.verb == FVM_PATH_LINE ? 1 :
                command.verb == FVM_PATH_QUADRATIC ? 2 : 3;
            Point control[4];
            control[0] = current;
            for (unsigned int n = 0; n < degree; ++n)
            {
                control[n + 1].x = command.x[n];
                control[n + 1].y = command.y[n];
            }
            result = degree == 1 ? append(contour, control[degree], work) :
                flatten(projection, control, degree, 0, contour, work);
            current = control[degree];
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    result = publish_contour(projection, contour, destination.path, work);
    if (result == FVM_OK)
    {
        *out = destination.path;
        destination.path = 0;
    }
    return result;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
}
