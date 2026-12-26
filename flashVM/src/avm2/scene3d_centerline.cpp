/* Copyright (c) 2026 bhgv
 * EN: Clip projected open centerline segments without creating boundary edges.
 * RU: Отсекать отрезки проецируемой оси без создания граничных рёбер.
 */
#include "scene3d_path_common.hpp"

namespace fvm_avm2
{
namespace
{

/* EN: Restrict the segment [a,b] to the five halfspaces. lo/hi are its
 * retained parameters; an empty interval means invisible. Charge all work.
 * RU: Ограничить отрезок [a,b] пятью полуплоскостями. lo/hi — сохранённые
 * параметры; пустой интервал невидим. Учитывать всю работу. */
FVM_Result segment(const Projection &p, const Point &a, const Point &b,
    double &lo, double &hi, Work &work)
{
    lo = 0;
    hi = 1;
    for (unsigned row = 0; row < 5; ++row)
    {
        if (!work.take())
        {
            return FVM_UNSUPPORTED;
        }
        const double left = evaluate(p.rows[row], a);
        const double right = evaluate(p.rows[row], b);
        if (!finite(left) || !finite(right))
        {
            return FVM_INVALID_ARGUMENT;
        }
        if (left < 0 && right < 0)
        {
            lo = 1;
            hi = 0;
            break;
        }
        if (left < 0 || right < 0)
        {
            const double scale = std::fabs(left) > std::fabs(right) ?
                std::fabs(left) : std::fabs(right);
            const double l = std::fabs(left) / scale;
            const double r = std::fabs(right) / scale;
            const double t = l / (l + r);
            if (left < 0 && t > lo)
            {
                lo = t;
            }
            if (right < 0 && t < hi)
            {
                hi = t;
            }
        }
        if (lo >= hi)
        {
            break;
        }
    }
    return FVM_OK;
}


/* EN: Emit one clipped point into path, with the supplied MOVE/LINE verb.
 * Reject nonfinite or numerically unsafe divisions, preserving caller output.
 * RU: Выдать отсечённую точку с командой MOVE/LINE. При неконечном или
 * численно ненадёжном делении не публиковать результат вызывающему. */
FVM_Result emit(const Projection &p, const Point &point, FVM_PathVerb verb,
    FVM_Path *path, Work &work)
{
    if (!work.take())
    {
        return FVM_UNSUPPORTED;
    }
    FVM_PathCommand cmd = {};
    cmd.verb = verb;
    const double w = evaluate(p.plane.w, point);
    const double z = evaluate(p.plane.scaled_z, point);
    const double depth = w + z;
    const double magnitude = std::fabs(w) + std::fabs(z) + p.near_depth;
    if (!finite(magnitude) || depth < p.near_depth - Roundoff * magnitude ||
        !scene3d_plane_project(p.plane, point.x, point.y, cmd.x[0], cmd.y[0]) ||
        !clamp(cmd.x[0], p.viewport.x_min, p.viewport.x_max) ||
        !clamp(cmd.y[0], p.viewport.y_min, p.viewport.y_max))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_path_add(path, &cmd);
}


/* EN: Preserve explicit closed contours if entirely visible. For a clipped
 * ring, begin at an outside vertex so a visible chain never splits at its
 * arbitrary original seam. Every invisible interval breaks the chain.
 * RU: Сохранить явно замкнутый целиком видимый контур. Отсечённое кольцо
 * начать с внешней вершины, чтобы не разрывать видимую цепочку на исходном
 * шве. Каждый невидимый интервал прерывает цепочку. */
FVM_Result publish_centerline(const Projection &p, Contour &contour, FVM_Path *path,
    Work &work, bool closed)
{
    if (closed && contour.size() > 1 && contour[0].x == contour.back().x &&
        contour[0].y == contour.back().y)
    {
        contour.pop_back();
    }
    const size_t count = contour.size();
    if (count < 2)
    {
        contour.clear();
        return FVM_OK;
    }
    size_t first = 0;
    bool intact = closed;
    if (closed)
    {
        for (size_t i = 0; intact && i < count; ++i)
        {
            for (unsigned row = 0; row < 5; ++row)
            {
                if (!work.take())
                {
                    return FVM_UNSUPPORTED;
                }
                const double value = evaluate(p.rows[row], contour[i]);
                if (!finite(value))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                if (value < 0)
                {
                    first = i;
                    intact = false;
                    break;
                }
            }
        }
    }
    bool connected = false;
    const size_t edges = closed ? count : count - 1;
    for (size_t i = 0; i < edges; ++i)
    {
        const Point &a = contour[(first + i) % count];
        const Point &b = contour[(first + i + 1) % count];
        double lo = 0;
        double hi = 1;
        FVM_Result result = segment(p, a, b, lo, hi, work);
        if (result != FVM_OK)
        {
            return result;
        }
        if (lo >= hi)
        {
            connected = false;
            continue;
        }
        if (!connected || lo > 0)
        {
            result = emit(p, interpolate(a, b, lo), FVM_PATH_MOVE, path, work);
        }
        if (result == FVM_OK)
        {
            if (intact && i + 1 == edges)
            {
                if (!work.take())
                {
                    return FVM_UNSUPPORTED;
                }
                FVM_PathCommand cmd = {};
                cmd.verb = FVM_PATH_CLOSE;
                result = fvm_path_add(path, &cmd);
            }
            else
            {
                result = emit(p, interpolate(a, b, hi), FVM_PATH_LINE, path, work);
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
        connected = hi == 1;
    }
    contour.clear();
    return FVM_OK;
}
}


/* EN/RU: See scene3d_math.hpp. / См. scene3d_math.hpp. */
FVM_Result scene3d_project_centerline(const FVM_Scene3DPlane &plane, const FVM_Path &local,
    const FVM_PathBounds &viewport, double near_depth, double tolerance,
    unsigned long max_work, FVM_Path **out)
{
    return project_path(plane, local, viewport, near_depth, tolerance, max_work, out, publish_centerline);
}
}
