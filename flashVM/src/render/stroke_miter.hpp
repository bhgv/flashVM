/* Copyright (c) 2026 bhgv
 * EN: Compute the outer vertices of a Flash-style clipped miter join.
 * RU: Вычисление внешних вершин обрезанного углового соединения Flash.
 */
#ifndef FVM_RENDER_STROKE_MITER_HPP
#define FVM_RENDER_STROKE_MITER_HPP /* Private outer-join geometry. */
#include <cmath>

namespace fvm_stroke
{


/* EN: Points on the outer edges before and after the perpendicular cut.
 * RU: Точки на внешних рёбрах до и после отсечения перпендикуляром. */
struct Miter
{
    double bx; /* Horizontal point on the incoming edge. */
    double by; /* Vertical point on the incoming edge. */
    double cx; /* Horizontal point on the outgoing edge. */
    double cy; /* Vertical point on the outgoing edge. */
    double mx; /* Horizontal coordinate at the tip or start of the cut. */
    double my; /* Vertical coordinate at the tip or start of the cut. */
    double nx; /* Horizontal coordinate at the tip or end of the cut. */
    double ny; /* Vertical coordinate at the tip or end of the cut. */
};


/* EN: Compute the miter around (x,y) between unit directions (ux,uy)
 * and (vx,vy). The limit is measured in half stroke widths. Return false
 * for a continuation without a join.
 * RU: Построить соединение у (x,y) между единичными (ux,uy) и (vx,vy).
 * Предел измеряется в половинах толщины. Вернуть false для прямого продолжения. */
inline bool clipped_miter(double x, double y, double ux, double uy, double vx, double vy,
    double radius, double limit, Miter &out)
{
    const double cross = ux * vy - uy * vx;
    const double dot = ux * vx + uy * vy;
    if (!cross && dot > 0)
    {
        return false;
    }
    const double side = cross > 0 ? -1.0 : 1.0;
    const double bx = -side * uy, by = side * ux;
    const double cx = -side * vy, cy = side * vx;
    out.bx = x + radius * bx;
    out.by = y + radius * by;
    out.cx = x + radius * cx;
    out.cy = y + radius * cy;
    const double sx = (bx + cx) / 2.0, sy = (by + cy) / 2.0;
    const double projection = std::sqrt(sx * sx + sy * sy);
    if (!projection)
    {
        const double extension = radius * limit;
        out.mx = out.bx + extension * ux;
        out.my = out.by + extension * uy;
        out.nx = out.cx + extension * ux;
        out.ny = out.cy + extension * uy;
    }
    else if (limit * projection >= 1.0)
    {
        const double scale = radius / (projection * projection);
        out.mx = out.nx = x + sx * scale;
        out.my = out.ny = y + sy * scale;
    }
    else
    {
        /* EN: Interpolate along the outer edges without first forming the unbounded tip.
         * RU: Интерполировать вдоль рёбер без вычисления неограниченной вершины. */
        const double cut = (limit - projection) / (1.0 - projection * projection);
        const double keep = 1.0 - cut * projection;
        const double dx = (sx / projection) * cut, dy = (sy / projection) * cut;
        out.mx = x + radius * (keep * bx + dx);
        out.my = y + radius * (keep * by + dy);
        out.nx = x + radius * (keep * cx + dx);
        out.ny = y + radius * (keep * cy + dy);
    }
    return true;
}
}
#endif
