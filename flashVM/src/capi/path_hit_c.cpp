/* FlashVM: backend-independent fill and selected cap/join point hits and straight/round-curve bounds. */
#include "flashvm/path.h"
#include "path_geometry_constants.h"
#include "../render/quality_internal.hpp"
#include "../render/stroke_miter.hpp"
#include "../render/curve_bounds.hpp"
#include <cmath>
#include <cfloat>
#include <climits>
#include <cstring>

#include "path_hit_query.inc"
#include "path_hit_curve.inc"


/* Two-Diff residual: force each intermediate to double storage, including on
 * extended-register targets. Reject subtraction that loses any low component.
 * Construction: Shewchuk, Adaptive Precision Floating-Point Arithmetic (1997). */
static bool linear_difference(double point, double origin, double &difference)
{
    volatile double high = point - origin;
    volatile double virtual_origin = point - high;
    volatile double virtual_point = high + virtual_origin;
    volatile double origin_tail = virtual_origin - origin;
    volatile double point_tail = point - virtual_point;
    volatile double residual = point_tail + origin_tail;
    difference = high;
    return residual == 0;
}


/* Power-of-two scaling is exact here and only increases magnitude. The endpoint
 * span bounds every control vector, so no scaled coordinate can overflow. */
static bool linear_vector_coordinate(double difference, int shift, double &scaled)
{
    scaled = std::ldexp(difference, shift);
    return scaled == std::floor(scaled);
}


/* Controls inside a collinear endpoint interval describe exactly its segment for
 * quadratic and cubic Beziers, even when cubic controls are not ordered. The
 * scalar cubic derivative is nonnegative at all four control-box vertices:
 * t*t, 2*t*(1-t), (1-2*t)^2 and (1-t)^2, hence throughout their convex hull.
 * Axis paths admit arbitrary finite coordinates. Other paths require exact
 * origin subtraction and integral relative vectors after adaptive binary scaling.
 * Scaled vectors stay below 2^25, products below 2^50 and cross differences below
 * 2^51; at least 53 mantissa bits make the determinant exact. */
static bool linear_curve_segment(double x, double y, const FVM_PathCommand &command, unsigned count)
{
    const double end_x = command.x[count - 1], end_y = command.y[count - 1];
    const double low_x = x < end_x ? x : end_x, high_x = x > end_x ? x : end_x;
    const double low_y = y < end_y ? y : end_y, high_y = y > end_y ? y : end_y;
    for (unsigned i = 0; i < count; ++i)
    {
        if (!(command.x[i] >= low_x && command.x[i] <= high_x && command.y[i] >= low_y && command.y[i] <= high_y))
        {
            return false;
        }
    }
    if (x == end_x || y == end_y)
    {
        return true;
    }
    if (FLT_RADIX != FVM_PATH_GEOMETRY_LINEAR_RADIX || DBL_MANT_DIG < FVM_PATH_GEOMETRY_LINEAR_MANTISSA_BITS)
    {
        return false;
    }
    double dx, dy;
    if (!linear_difference(end_x, x, dx) || !linear_difference(end_y, y, dy))
    {
        return false;
    }
    const double span = std::fabs(dx) > std::fabs(dy) ? std::fabs(dx) : std::fabs(dy);
    int exponent = 0;
    std::frexp(span, &exponent);
    if (exponent < FVM_PATH_GEOMETRY_LINEAR_VECTOR_BITS - INT_MAX)
    {
        return false;
    }
    const int shift = FVM_PATH_GEOMETRY_LINEAR_VECTOR_BITS - exponent;
    double ex, ey;
    if (!linear_vector_coordinate(dx, shift, ex) || !linear_vector_coordinate(dy, shift, ey))
    {
        return false;
    }
    for (unsigned i = 0; i < count; ++i)
    {
        double px, py, sx, sy;
        if (!linear_difference(command.x[i], x, px) || !linear_difference(command.y[i], y, py) ||
            !linear_vector_coordinate(px, shift, sx) || !linear_vector_coordinate(py, shift, sy) || sx * ey != sy * ex)
        {
            return false;
        }
    }
    return true;
}


/* Test a point against implicitly closed fills or connected strokes with the selected
 * private geometry policy; public callers retain their legacy round-distance policy. */
static FVM_Result hit_test(const FVM_Path *path,
                           double x,
                           double y,
                           double width,
                           int even_odd,
                           int *out,
                           bool styled,
                           FVM_StrokeCaps cap,
                           unsigned join,
                           double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT,
                           FVM_PathBounds *extent = 0,
                           int *has_segments = 0)
{
    if (!path || !out || !(x >= -2000000 && x <= 2000000 && y >= -2000000 && y <= 2000000) ||
        !(width >= 0 && width <= FVM_PATH_GEOMETRY_MAX_STROKE_WIDTH) || (even_odd != 0 && even_odd != 1) ||
        !cap.valid() || join > FVM_STROKE_JOIN_MITER ||
        !(miter_limit >= FVM_STROKE_MITER_MIN_LIMIT && miter_limit <= FVM_STROKE_MITER_MAX_LIMIT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = 0;


    Query query(x, y, width, styled, cap, join, extent != 0, miter_limit);
    double first_x = 0, first_y = 0, current_x = 0, current_y = 0;
    bool open = false;
    for (size_t i = 0; i < fvm_path_count(path); ++i)
    {
        FVM_PathCommand command;
        FVM_Result result = fvm_path_get(path, i, &command);
        if (result != FVM_OK)
        {
            return result;
        }
        if (command.verb == FVM_PATH_MOVE)
        {
            if (open && !width)
            {
                query.line(current_x, current_y, first_x, first_y);
            }
            query.finish(false);
            first_x = current_x = command.x[0];
            first_y = current_y = command.y[0];
            open = true;
        }
        else if (command.verb == FVM_PATH_CLOSE)
        {
            if (open)
            {
                query.line(current_x, current_y, first_x, first_y);
            }
            query.finish(true);
            current_x = first_x;
            current_y = first_y;
            open = false;
        }
        else if (command.verb == FVM_PATH_LINE)
        {
            query.line(current_x, current_y, command.x[0], command.y[0]);
            current_x = command.x[0];
            current_y = command.y[0];
        }
        else
        {
            unsigned degree = command.verb == FVM_PATH_QUADRATIC ? FVM_PATH_GEOMETRY_QUADRATIC_POINTS
                                                                 : FVM_PATH_GEOMETRY_CUBIC_POINTS;
            if (extent)
            {
                /* Reuse finite bodies/caps/joins only when the curve is exactly a segment.
                 * Other curves leave both outputs untouched for the managed fallback. */
                if (!linear_curve_segment(current_x, current_y, command, degree))
                {
                    return FVM_UNSUPPORTED;
                }
                query.line(current_x, current_y, command.x[degree - 1], command.y[degree - 1]);
                current_x = command.x[degree - 1];
                current_y = command.y[degree - 1];
                continue;
            }
            double cx[4], cy[4];
            cx[0] = current_x;
            cy[0] = current_y;
            for (unsigned k = 0; k < degree; ++k)
            {
                cx[k + 1] = command.x[k];
                cy[k + 1] = command.y[k];
            }
            curve(query, cx, cy, degree, 0);
            current_x = cx[degree];
            current_y = cy[degree];
        }
        if (query.edge && !extent)
        {
            *out = 1;
            return FVM_OK;
        }
    }
    if (open && !width)
    {
        query.line(current_x, current_y, first_x, first_y);
    }
    query.finish(false);
    *out = query.edge || (!width && (even_odd ? query.winding % 2 != 0 : query.winding != 0));
    if (extent)
    {
        *extent = query.extent;
        *has_segments = query.have_extent ? 1 : 0;
    }
    return FVM_OK;
}


/* Preserve the public round-ended distance query and its existing C89 ABI. */
extern "C" FVM_Result fvm_path_hit_test(const FVM_Path *path, double x, double y, double width, int even_odd, int *out)
{
    return hit_test(path, x, y, width, even_odd, out, false, FVM_STROKE_CAP_ROUND, FVM_STROKE_JOIN_ROUND);
}


/* Query selected private strokes independently of AGG/Cairo or a rendering surface. */
FVM_Result fvm_path_hit_test_style(
    const FVM_Path *path, double x, double y, double width, int even_odd, int *out, FVM_StrokeCaps cap, unsigned join,
    double miter_limit)
{
    return hit_test(path, x, y, width, even_odd, out, true, cap, join, miter_limit);
}


/* Measure the centerline of nonconstant round-stroked segments analytically.
 * Round caps and joins form the radius-neighborhood of this centerline, so its
 * axis extrema expand by exactly half the width. Isolated Moves are excluded.
 * All results stay local until the complete borrowed path has been validated. */
static FVM_Result round_stroke_bounds(const FVM_Path *path, double width, FVM_PathBounds *out, int *has_segments)
{
    FVM_PathBounds box = {0, 0, 0, 0};
    double x = 0, y = 0, sx = 0, sy = 0;
    bool any = false;
    for (size_t i = 0; i < fvm_path_count(path); ++i)
    {
        FVM_PathCommand command;
        FVM_Result result = fvm_path_get(path, i, &command);
        if (result != FVM_OK)
        {
            return result;
        }
        if (command.verb == FVM_PATH_MOVE)
        {
            x = sx = command.x[0];
            y = sy = command.y[0];
            continue;
        }
        unsigned count = command.verb == FVM_PATH_CUBIC       ? FVM_PATH_GEOMETRY_CUBIC_POINTS
                         : command.verb == FVM_PATH_QUADRATIC ? FVM_PATH_GEOMETRY_QUADRATIC_POINTS
                                                              : 1;
        if (command.verb == FVM_PATH_CLOSE)
        {
            command.x[0] = sx;
            command.y[0] = sy;
        }
        bool nonconstant = false;
        for (unsigned n = 0; n < count; ++n)
        {
            if (command.x[n] != x || command.y[n] != y)
            {
                nonconstant = true;
            }
        }
        if (nonconstant)
        {
            if (!any)
            {
                box.x_min = box.x_max = x;
                box.y_min = box.y_max = y;
                any = true;
            }
            else
            {
                fvm_geometry::extent(x, box.x_min, box.x_max);
                fvm_geometry::extent(y, box.y_min, box.y_max);
            }
            if (count == 1)
            {
                fvm_geometry::extent(command.x[0], box.x_min, box.x_max);
                fvm_geometry::extent(command.y[0], box.y_min, box.y_max);
            }
            else
            {
                fvm_geometry::curve_bounds(x,
                                           command.x[0],
                                           command.x[1],
                                           command.x[2],
                                           count == FVM_PATH_GEOMETRY_CUBIC_POINTS,
                                           box.x_min,
                                           box.x_max);
                fvm_geometry::curve_bounds(y,
                                           command.y[0],
                                           command.y[1],
                                           command.y[2],
                                           count == FVM_PATH_GEOMETRY_CUBIC_POINTS,
                                           box.y_min,
                                           box.y_max);
            }
        }
        x = command.x[count - 1];
        y = command.y[count - 1];
    }
    if (any)
    {
        double radius = width / 2;
        box.x_min -= radius;
        box.y_min -= radius;
        box.x_max += radius;
        box.y_max += radius;
    }
    *out = box;
    *has_segments = any ? 1 : 0;
    return FVM_OK;
}


/* Measure straight selected strokes or analytic round/round Bezier strokes. */
FVM_Result fvm_path_stroke_bounds_style(
    const FVM_Path *path, double width, FVM_StrokeCaps cap, unsigned join, FVM_PathBounds *out, int *has_segments,
    double miter_limit)
{
    if (!path || !out || !has_segments || !(width > 0 && width <= FVM_PATH_GEOMETRY_MAX_STROKE_WIDTH) ||
        !cap.valid() || join > FVM_STROKE_JOIN_MITER ||
        !(miter_limit >= FVM_STROKE_MITER_MIN_LIMIT && miter_limit <= FVM_STROKE_MITER_MAX_LIMIT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (cap.start == FVM_STROKE_CAP_ROUND && cap.end == FVM_STROKE_CAP_ROUND && join == FVM_STROKE_JOIN_ROUND)
    {
        return round_stroke_bounds(path, width, out, has_segments);
    }
    int ignored = 0;
    return hit_test(path, 0, 0, width, 0, &ignored, true, cap, join, miter_limit, out, has_segments);
}
