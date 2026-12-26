/* Copyright (c) 2026 bhgv
 * EN: Project filled vector contours; clip in the local homogeneous plane.
 * RU: Проецировать контуры заливки; отсекать в локальной однородной плоскости.
 */
#include "scene3d_path_common.hpp"

namespace fvm_avm2
{
namespace
{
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


/* EN: Project only after clipping; preserve the caller's fill convention.
 * RU: Проецировать лишь после отсечения; сохранить правило заливки вызывающего. */
FVM_Result publish_contour(const Projection &p, Contour &contour, FVM_Path *path, Work &work, bool)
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
{
    return project_path(plane, local, viewport, near_depth, tolerance, max_work, out, publish_contour);
}
}
