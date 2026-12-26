/* Copyright (c) 2026 bhgv
 * EN: Expand a normal-width stroke before a projective transform.
 * RU: Развернуть обводку normal до перспективного преобразования.
 */
#include "flashvm/stroke_outline.h"
#include "../render/stroke_miter.hpp"
#include "../render/stroke_constants.h"
#include "../details/vector.hpp"
#include <cmath>
#include <new>

namespace
{
const double Pi = 3.14159265358979323846;

struct Point
{
    double x, y;
    bool smooth; /* EN: internal curve joint. RU: внутренний стык кривой. */
};

typedef fvm_detail::vector<Point> Contour;

Point point(double x, double y, bool smooth = false)
{
    Point p = {x, y, smooth};
    return p;
}

struct PathOwner
{
    FVM_Path *path;
    PathOwner() : path(0) {}
    ~PathOwner() { fvm_path_destroy(path); }
};

struct Work
{
    unsigned long left;
    explicit Work(unsigned long count) : left(count) {}
    bool take(unsigned long count = 1)
    {
        if (count > left)
        {
            return false;
        }
        left -= count;
        return true;
    }
};

/* EN: Normalize even very short distinct segments without squaring tiny
 * coordinates. RU: Нормировать даже очень короткие ненулевые отрезки. */
bool tangent(const Point &a, const Point &b, double &x, double &y)
{
    x = b.x - a.x;
    y = b.y - a.y;
    const double scale = std::fabs(x) > std::fabs(y) ? std::fabs(x) : std::fabs(y);
    if (!scale)
    {
        return false;
    }
    x /= scale;
    y /= scale;
    const double length = std::sqrt(x * x + y * y);
    x /= length;
    y /= length;
    return true;
}

bool same(const Point &a, const Point &b)
{
    return a.x == b.x && a.y == b.y;
}

/* EN: Emit a convex primitive exactly once with a positive winding.
 * RU: Выдать выпуклый примитив один раз с положительным обходом. */
FVM_Result polygon(FVM_Path *path, const Point *p, unsigned count, Work &work)
{
    if (!work.take(count + 1U))
    {
        return FVM_UNSUPPORTED;
    }
    double area = 0;
    for (unsigned i = 1; i + 1 < count; ++i)
    {
        area += (p[i].x - p[0].x) * (p[i + 1].y - p[0].y) -
            (p[i].y - p[0].y) * (p[i + 1].x - p[0].x);
    }
    if (!area)
    {
        return FVM_OK;
    }
    for (unsigned i = 0; i < count; ++i)
    {
        const Point &v = p[area > 0 ? i : count - 1 - i];
        FVM_PathCommand cmd = {};
        cmd.verb = i ? FVM_PATH_LINE : FVM_PATH_MOVE;
        cmd.x[0] = v.x;
        cmd.y[0] = v.y;
        const FVM_Result r = fvm_path_add(path, &cmd);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    FVM_PathCommand cmd = {};
    cmd.verb = FVM_PATH_CLOSE;
    return fvm_path_add(path, &cmd);
}

/* EN: A semicircle or outer join sector, approximated with bounded sagitta.
 * Preserve the exact supplied boundary directions at both ends.
 * RU: Полукруг или внешний сектор стыка с ограниченной стрелой дуги.
 * Сохранить точные заданные направления на обоих концах. */
FVM_Result sector(FVM_Path *path, const Point &center, double radius,
    double bx, double by, double ex, double ey, double sweep, double tolerance, Work &work)
{
    if (!sweep)
    {
        return FVM_OK;
    }
    /* 1-cos(a/2) <= a*a/8; cap at pi/2 to retain a nondegenerate semicircle. */
    const double step = std::sqrt(8 * tolerance / radius);
    const double bounded = step < Pi / 2 ? step : Pi / 2;
    const double requested = std::ceil(std::fabs(sweep) / bounded);
    if (!(requested >= 1 && requested <= work.left) || requested + 3 > work.left)
    {
        return FVM_UNSUPPORTED;
    }
    const unsigned count = static_cast<unsigned>(requested);
    const double angle = std::atan2(by, bx);
    Contour points;
    points.push_back(center);
    points.push_back(point(center.x + radius * bx, center.y + radius * by));
    for (unsigned i = 1; i < count; ++i)
    {
        const double a = angle + sweep * i / count;
        points.push_back(point(center.x + radius * std::cos(a), center.y + radius * std::sin(a)));
    }
    points.push_back(point(center.x + radius * ex, center.y + radius * ey));
    return polygon(path, &points[0], static_cast<unsigned>(points.size()), work);
}

/* EN: Add a butt-ended body. Separate caps/turns share its boundary edges.
 * RU: Добавить тело с плоскими торцами; торцы/стыки используют его границы. */
FVM_Result body(FVM_Path *path, const Point &a, const Point &b, double radius, Work &work)
{
    double ux, uy;
    if (!tangent(a, b, ux, uy))
    {
        return FVM_OK;
    }
    const double nx = -uy * radius, ny = ux * radius;
    const Point p[] = {point(a.x + nx, a.y + ny), point(a.x - nx, a.y - ny),
        point(b.x - nx, b.y - ny), point(b.x + nx, b.y + ny)};
    return polygon(path, p, 4, work);
}

FVM_Result cap(FVM_Path *path, const Point &endpoint, const Point &inside,
    double radius, unsigned style, double tolerance, Work &work)
{
    double ux, uy;
    if (style == FVM_PATH_STROKE_CAP_BUTT || !tangent(inside, endpoint, ux, uy))
    {
        return FVM_OK;
    }
    if (style == FVM_PATH_STROKE_CAP_ROUND)
    {
        return sector(path, endpoint, radius, uy, -ux, -uy, ux, Pi, tolerance, work);
    }
    const double nx = -uy * radius, ny = ux * radius;
    const double dx = ux * radius, dy = uy * radius;
    const Point p[] = {point(endpoint.x + nx, endpoint.y + ny),
        point(endpoint.x - nx, endpoint.y - ny),
        point(endpoint.x - nx + dx, endpoint.y - ny + dy),
        point(endpoint.x + nx + dx, endpoint.y + ny + dy)};
    return polygon(path, p, 4, work);
}

/* EN: Match the selected straight-stroke miter/bevel policy, including
 * reversals. Smooth subdivision points always use round joints.
 * RU: Согласовать прямые стыки miter/bevel, включая разворот. На внутренних
 * точках разбиения кривой всегда использовать round. */
FVM_Result turn(FVM_Path *path, const Point &a, const Point &b, const Point &c,
    double radius, unsigned style, double limit, double tolerance, Work &work)
{
    double ux, uy, vx, vy;
    if (!tangent(a, b, ux, uy) || !tangent(b, c, vx, vy))
    {
        return FVM_OK;
    }
    const double cross = ux * vy - uy * vx;
    const double dot = ux * vx + uy * vy;
    if (!cross && dot > 0)
    {
        return FVM_OK;
    }
    const double side = cross > 0 ? -1 : 1;
    const double bx = -side * uy, by = side * ux;
    const double ex = -side * vy, ey = side * vx;
    if (b.smooth || style == FVM_PATH_STROKE_JOIN_ROUND)
    {
        /* atan2 signed zero is platform dependent for an exact reversal. */
        const double sweep = cross ? std::atan2(cross, dot) : -Pi;
        return sector(path, b, radius, bx, by, ex, ey, sweep, tolerance, work);
    }
    if (style == FVM_PATH_STROKE_JOIN_MITER)
    {
        fvm_stroke::Miter m;
        if (fvm_stroke::clipped_miter(b.x, b.y, ux, uy, vx, vy, radius, limit, m))
        {
            const Point p[] = {b, point(m.bx, m.by), point(m.mx, m.my), point(m.nx, m.ny),
                point(m.cx, m.cy)};
            return polygon(path, p, 5, work);
        }
        return FVM_OK;
    }
    const Point p[] = {b, point(b.x + radius * bx, b.y + radius * by),
        point(b.x + radius * ex, b.y + radius * ey)};
    return polygon(path, p, 3, work);
}

FVM_Result append(Contour &contour, const Point &p, Work &work)
{
    if (!work.take())
    {
        return FVM_UNSUPPORTED;
    }
    if (contour.empty() || !same(contour.back(), p))
    {
        contour.push_back(p);
    }
    return FVM_OK;
}

/* EN: Distance to the endpoint segment, not the infinite line; collinear
 * curves which reverse must still be subdivided.
 * RU: Расстояние до отрезка, не до прямой; коллинеарные кривые с возвратом
 * тоже необходимо разбивать. */
bool flat(const Point *p, unsigned degree, double tolerance)
{
    double ux, uy;
    const bool segment = tangent(p[0], p[degree], ux, uy);
    const double length = segment ?
        (p[degree].x - p[0].x) * ux + (p[degree].y - p[0].y) * uy : 0;
    for (unsigned i = 1; i < degree; ++i)
    {
        double x = p[i].x - p[0].x, y = p[i].y - p[0].y;
        if (segment)
        {
            const double along = x * ux + y * uy;
            const double clamped = along < 0 ? 0 : along > length ? length : along;
            x -= clamped * ux;
            y -= clamped * uy;
        }
        if (x * x + y * y > tolerance * tolerance)
        {
            return false;
        }
    }
    return true;
}

FVM_Result flatten(Contour &contour, const Point *p, unsigned degree,
    double tolerance, unsigned depth, Work &work)
{
    if (!work.take())
    {
        return FVM_UNSUPPORTED;
    }
    if (flat(p, degree, tolerance))
    {
        return append(contour, point(p[degree].x, p[degree].y, true), work);
    }
    if (depth >= 20)
    {
        return FVM_UNSUPPORTED;
    }
    Point work_points[4], left[4], right[4];
    for (unsigned i = 0; i <= degree; ++i)
    {
        work_points[i] = p[i];
    }
    left[0] = p[0];
    right[degree] = p[degree];
    for (unsigned level = 1; level <= degree; ++level)
    {
        for (unsigned i = 0; i <= degree - level; ++i)
        {
            work_points[i] = point((work_points[i].x + work_points[i + 1].x) / 2,
                (work_points[i].y + work_points[i + 1].y) / 2);
        }
        left[level] = work_points[0];
        right[degree - level] = work_points[degree - level];
    }
    FVM_Result r = flatten(contour, left, degree, tolerance, depth + 1, work);
    return r == FVM_OK ? flatten(contour, right, degree, tolerance, depth + 1, work) : r;
}

FVM_Result publish(FVM_Path *path, Contour &p, bool closed, double radius,
    unsigned start_cap, unsigned end_cap, unsigned join, double limit, double tolerance, Work &work)
{
    if (closed && p.size() > 1 && same(p[0], p.back()))
    {
        p.pop_back();
    }
    const size_t count = p.size();
    if (count < 2)
    {
        p.clear();
        return FVM_OK;
    }
    FVM_Result r = FVM_OK;
    const size_t edges = closed ? count : count - 1;
    for (size_t i = 0; i < edges && r == FVM_OK; ++i)
    {
        r = body(path, p[i], p[(i + 1) % count], radius, work);
    }
    for (size_t i = closed ? 0 : 1; i < (closed ? count : count - 1) && r == FVM_OK; ++i)
    {
        r = turn(path, p[(i + count - 1) % count], p[i], p[(i + 1) % count],
            radius, join, limit, tolerance, work);
    }
    if (!closed && r == FVM_OK)
    {
        r = cap(path, p[0], p[1], radius, start_cap, tolerance, work);
        if (r == FVM_OK)
        {
            r = cap(path, p[count - 1], p[count - 2], radius, end_cap, tolerance, work);
        }
    }
    p.clear();
    return r;
}
}

/* EN/RU: Public, transactional C API / Публичный транзакционный C API. */
extern "C" FVM_Result fvm_path_stroke_outline(const FVM_Path *centerline, double width,
    unsigned start_cap, unsigned end_cap, unsigned join, double limit,
    double tolerance, unsigned long max_work, FVM_Path **out)
try
{
    if (!centerline || !out || !(width > 0 && width <= 4096) ||
        start_cap > FVM_PATH_STROKE_CAP_SQUARE || end_cap > FVM_PATH_STROKE_CAP_SQUARE ||
        join > FVM_PATH_STROKE_JOIN_MITER ||
        !(limit >= FVM_STROKE_MITER_MIN_LIMIT && limit <= FVM_STROKE_MITER_MAX_LIMIT) ||
        !(tolerance >= 1e-6 && tolerance <= 1) ||
        !max_work || max_work > FVM_PATH_STROKE_OUTLINE_MAX_WORK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    PathOwner destination;
    FVM_Result r = fvm_path_create(&destination.path);
    if (r != FVM_OK)
    {
        return r;
    }
    Contour contour;
    Work work(max_work);
    const size_t count = fvm_path_count(centerline);
    for (size_t i = 0; i < count; ++i)
    {
        if (!work.take())
        {
            return FVM_UNSUPPORTED;
        }
        FVM_PathCommand command;
        r = fvm_path_get(centerline, i, &command);
        if (r != FVM_OK)
        {
            return r;
        }
        if (command.verb == FVM_PATH_MOVE || command.verb == FVM_PATH_CLOSE)
        {
            r = publish(destination.path, contour, command.verb == FVM_PATH_CLOSE, width / 2,
                start_cap, end_cap, join, limit, tolerance, work);
            if (r == FVM_OK && command.verb == FVM_PATH_MOVE)
            {
                r = append(contour, point(command.x[0], command.y[0]), work);
            }
        }
        else if (contour.empty())
        {
            return FVM_INVALID_ARGUMENT;
        }
        else if (command.verb == FVM_PATH_LINE)
        {
            r = append(contour, point(command.x[0], command.y[0]), work);
        }
        else
        {
            const unsigned degree = command.verb == FVM_PATH_QUADRATIC ? 2 : 3;
            Point p[4];
            p[0] = contour.back();
            for (unsigned j = 0; j < degree; ++j)
            {
                p[j + 1] = point(command.x[j], command.y[j]);
            }
            r = flatten(contour, p, degree, tolerance, 0, work);
            if (r == FVM_OK)
            {
                contour.back().smooth = false;
            }
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    r = publish(destination.path, contour, false, width / 2,
        start_cap, end_cap, join, limit, tolerance, work);
    if (r == FVM_OK)
    {
        *out = destination.path;
        destination.path = 0;
    }
    return r;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
