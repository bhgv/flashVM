/* Copyright (c) 2026 bhgv
 * EN: Track contour geometry for backend-independent stroke bounds and shape hits.
 * RU: Анализ контуров для вычисления границ и попаданий без растеризации.
 */
#include <algorithm>

namespace
{ /* Ray-crossing and distance state for one query across all path contours. */

const double FillEdgeTolerance = 0.000001; /* Distance that counts as a fill boundary hit. */


struct Query
{
    double x, y;        /* Query coordinates in the same space as path commands. */
    double radius;      /* Half the requested stroke width; zero selects filled contours. */
    bool styled;        /* Explicit private cap/join policy; public queries retain legacy distances. */
    FVM_StrokeCaps cap;  /* Styles of the first and last endpoints. */
    unsigned join;      /* Form of the turns between segments. */
    double miter_limit; /* Maximum distance of the outer corner in half stroke widths. */
    bool segment;       /* Whether this contour has a nonzero tangent. */
    double first_x, first_y, first_dx, first_dy; /* Initial point and unit tangent. */
    double last_x, last_y, last_dx, last_dy;     /* Last endpoint and unit tangent. */
    bool tracking;                               /* Whether this walk also measures exact straight-stroke extents. */
    bool have_extent;                            /* Whether a nonempty stroke primitive was accumulated. */
    FVM_PathBounds extent;                       /* Union of primitive endpoints and sector extrema. */
    long winding;                                /* Signed half-open ray intersections across all contours. */
    bool edge;                                   /* Whether a boundary or stroked segment already contains the point. */


    /* Initialize an empty query with no intersections. */
    Query(double px,
          double py,
          double width,
          bool selected = false,
          FVM_StrokeCaps selected_cap = FVM_STROKE_CAP_ROUND,
          unsigned selected_join = FVM_STROKE_JOIN_ROUND,
          bool measure = false,
          double selected_limit = FVM_STROKE_MITER_DEFAULT_LIMIT)
        : x(px), y(py), radius(width / 2), styled(selected), cap(selected_cap), join(selected_join),
          miter_limit(selected_limit), segment(false),
          first_x(0), first_y(0), first_dx(0), first_dy(0), last_x(0), last_y(0), last_dx(0), last_dy(0),
          tracking(measure), have_extent(false), winding(0), edge(false)
    {
        std::memset(&extent, 0, sizeof(extent));
    }


    /* Include one primitive extremum without allocation or a graphics backend. */
    void point(double px, double py)
    {
        if (!tracking)
        {
            return;
        }
        if (!have_extent)
        {
            extent.x_min = extent.x_max = px;
            extent.y_min = extent.y_max = py;
            have_extent = true;
        }
        else
        {
            if (px < extent.x_min)
            {
                extent.x_min = px;
            }
            if (py < extent.y_min)
            {
                extent.y_min = py;
            }
            if (px > extent.x_max)
            {
                extent.x_max = px;
            }
            if (py > extent.y_max)
            {
                extent.y_max = py;
            }
        }
    }


    /* Include a circular round cap or join, retaining boundary points. */
    void disk(double ax, double ay)
    {
        double dx = x - ax, dy = y - ay;
        if (radius * radius < DBL_MIN && radius > 0)
        { /* Reject distant components before division, then compare bounded ratios. */
            if (std::fabs(dx) > radius || std::fabs(dy) > radius)
            {
                return;
            }
            const double sx = dx / radius, sy = dy / radius;
            if (sx * sx + sy * sy <= 1)
            {
                edge = true;
            }
        }
        else if (dx * dx + dy * dy <= radius * radius)
        {
            edge = true;
        }
    }


    /* Include a bevel wedge using orientation signs, independent of raster backends. */
    void triangle(double ax, double ay, double bx, double by, double cx, double cy)
    {
        double span = std::fabs(bx - ax);
        const double deltas[] = {by - ay, cx - ax, cy - ay};
        for (unsigned i = 0; i < 3; ++i)
        {
            if (std::fabs(deltas[i]) > span)
            {
                span = std::fabs(deltas[i]);
            }
        }
        if (span > 0 && span * span < DBL_MIN)
        {
            /* A triangle cannot contain a point outside its coordinate box. This also
             * bounds the ratios before the local orientation products are evaluated. */
            const double low_x = ax < bx ? (ax < cx ? ax : cx) : (bx < cx ? bx : cx);
            const double high_x = ax > bx ? (ax > cx ? ax : cx) : (bx > cx ? bx : cx);
            const double low_y = ay < by ? (ay < cy ? ay : cy) : (by < cy ? by : cy);
            const double high_y = ay > by ? (ay > cy ? ay : cy) : (by > cy ? by : cy);
            if (x < low_x || x > high_x || y < low_y || y > high_y)
            {
                return;
            }
            const double px = (x - ax) / span, py = (y - ay) / span;
            bx = (bx - ax) / span;
            by = (by - ay) / span;
            cx = (cx - ax) / span;
            cy = (cy - ay) / span;
            const double a = bx * py - by * px;
            const double b = (cx - bx) * (py - by) - (cy - by) * (px - bx);
            const double c = -cx * (py - cy) + cy * (px - cx);
            const double area = bx * cy - by * cx;
            if (area && ((a >= 0 && b >= 0 && c >= 0) || (a <= 0 && b <= 0 && c <= 0)))
            {
                edge = true;
            }
            return;
        }
        double a = (bx - ax) * (y - ay) - (by - ay) * (x - ax);
        double b = (cx - bx) * (y - by) - (cy - by) * (x - bx);
        double c = (ax - cx) * (y - cy) - (ay - cy) * (x - cx);
        double area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
        if (area && ((a >= 0 && b >= 0 && c >= 0) || (a <= 0 && b <= 0 && c <= 0)))
        {
            edge = true;
        }
    }


    /* Complete a turn between normalized tangents; inner wedges are already in the bodies. */
    void turn(double ax, double ay, double ux, double uy, double vx, double vy)
    {
        double cross = ux * vy - uy * vx;
        if (!cross && ux * vx + uy * vy > 0)
        {
            return;
        }
        if (join == FVM_STROKE_JOIN_MITER)
        {
            fvm_stroke::Miter outer;
            if (fvm_stroke::clipped_miter(ax, ay, ux, uy, vx, vy, radius, miter_limit, outer))
            {
                point(outer.mx, outer.my);
                point(outer.nx, outer.ny);
                triangle(ax, ay, outer.bx, outer.by, outer.cx, outer.cy);
                triangle(outer.bx, outer.by, outer.mx, outer.my, outer.cx, outer.cy);
                triangle(outer.mx, outer.my, outer.nx, outer.ny, outer.cx, outer.cy);
            }
        }
        else if (join == FVM_STROKE_JOIN_ROUND)
        {
            if (tracking)
            {
                /* Sector endpoints already belong to the segment bodies. Only cardinal
                 * directions can add another axis-aligned extremum. */
                const double dx[] = {1, 0, -1, 0}, dy[] = {0, 1, 0, -1};
                for (unsigned i = 0; i < 4; ++i)
                {
                    if (dx[i] * ux + dy[i] * uy >= 0 && dx[i] * vx + dy[i] * vy <= 0)
                    {
                        point(ax + radius * dx[i], ay + radius * dy[i]);
                    }
                }
            }
            double qx = x - ax, qy = y - ay;
            /* Restrict to the outer sector: a whole disk would extend short butt-ended edges. */
            if (qx * ux + qy * uy >= 0 && qx * vx + qy * vy <= 0)
            {
                disk(ax, ay);
            }
        }
        else
        {
            const double normal = cross > 0 ? -radius : radius;
            const double bx = ax - normal * uy, by = ay + normal * ux;
            const double cx = ax - normal * vy, cy = ay + normal * vx;
            triangle(ax, ay, bx, by, cx, cy);
        }
    }


    /* EN: Include the chosen cap at (ax,ay), with (ux,uy) pointing out of the path.
     * RU: Учесть выбранный торец в (ax,ay) с направленной наружу касательной (ux,uy). */
    void endpoint(double ax, double ay, double ux, double uy, unsigned style)
    {
        if (style == FVM_STROKE_CAP_ROUND)
        {
            if (tracking)
            {
                const double dx[] = {1, 0, -1, 0};
                const double dy[] = {0, 1, 0, -1};
                for (unsigned index = 0; index < sizeof(dx) / sizeof(dx[0]); ++index)
                {
                    if (dx[index] * ux + dy[index] * uy >= 0)
                    {
                        point(ax + radius * dx[index], ay + radius * dy[index]);
                    }
                }
            }
            if ((x - ax) * ux + (y - ay) * uy >= 0)
            {
                disk(ax, ay);
            }
        }
        else if (style == FVM_STROKE_CAP_SQUARE)
        {
            point(ax + radius * (ux - uy), ay + radius * (uy + ux));
            point(ax + radius * (ux + uy), ay + radius * (uy - ux));
            double along = (x - ax) * ux + (y - ay) * uy;
            double across = (x - ax) * uy - (y - ay) * ux;
            if (along >= 0 && along <= radius && std::fabs(across) <= radius)
            {
                edge = true;
            }
        }
    }


    /* Finish one explicit contour; closed contours join the final and initial tangents. */
    void finish(bool closed)
    {
        if (styled && radius && segment)
        {
            if (closed)
            {
                turn(first_x, first_y, last_dx, last_dy, first_dx, first_dy);
            }
            else
            {
                endpoint(first_x, first_y, -first_dx, -first_dy, cap.start);
                endpoint(last_x, last_y, last_dx, last_dy, cap.end);
            }
        }
        segment = false;
    }


    /* Compare a legacy round stroke without squaring tiny lengths or radii.
     * Normalize only the tangent, clamp a distance along the finite segment,
     * then compare bounded residual/radius ratios. A constant segment is a disk. */
    void scaled_round(double ax, double ay, double dx, double dy)
    {
        double ex = x - ax, ey = y - ay;
        const double span = std::fabs(dx) > std::fabs(dy) ? std::fabs(dx) : std::fabs(dy);
        if (span > 0)
        {
            const double sx = dx / span, sy = dy / span;
            const double norm = std::sqrt(sx * sx + sy * sy);
            const double ux = sx / norm, uy = sy / norm;
            const double size = span * norm;
            double along = ex * ux + ey * uy;
            if (along < 0)
            {
                along = 0;
            }
            if (along > size)
            {
                along = size;
            }
            ex -= along * ux;
            ey -= along * uy;
        }
        /* Reject before division so a distant query cannot overflow the ratios. */
        if (std::fabs(ex) > radius || std::fabs(ey) > radius)
        {
            return;
        }
        const double sx = ex / radius, sy = ey / radius;
        if (sx * sx + sy * sy <= 1)
        {
            edge = true;
        }
    }


    /* Accumulate a fill crossing, a selected stroke body, or legacy round distance. */
    void line(double ax, double ay, double bx, double by)
    {
        double dx = bx - ax, dy = by - ay, length = dx * dx + dy * dy;
        if (styled && radius)
        {
            if (!dx && !dy)
            {
                return;
            }
            double size = std::sqrt(length), ux, uy;
            if (length >= DBL_MIN)
            {
                ux = dx / size;
                uy = dy / size;
            }
            else
            {
                /* Subnormal squared norms have reduced relative precision, even when nonzero.
                 * Scale before squaring throughout that range; preserve normal norms. */
                const double span = std::fabs(dx) > std::fabs(dy) ? std::fabs(dx) : std::fabs(dy);
                const double sx = dx / span, sy = dy / span;
                const double norm = std::sqrt(sx * sx + sy * sy);
                ux = sx / norm;
                uy = sy / norm;
                size = span * norm;
            }
            point(ax - uy * radius, ay + ux * radius);
            point(ax + uy * radius, ay - ux * radius);
            point(bx - uy * radius, by + ux * radius);
            point(bx + uy * radius, by - ux * radius);
            double along = (x - ax) * ux + (y - ay) * uy;
            double across = (x - ax) * uy - (y - ay) * ux;
            if (along >= 0 && along <= size && std::fabs(across) <= radius)
            {
                edge = true;
            }
            if (segment)
            {
                turn(ax, ay, last_dx, last_dy, ux, uy);
            }
            else
            {
                first_x = ax;
                first_y = ay;
                first_dx = ux;
                first_dy = uy;
                segment = true;
            }
            last_x = bx;
            last_y = by;
            last_dx = ux;
            last_dy = uy;
            return;
        }
        /* Keep ordinary legacy distances unchanged; avoid reduced-precision squares
         * only for a positive round radius or a subnormal squared segment norm. */
        if (!styled && radius > 0 && (length < DBL_MIN || radius * radius < DBL_MIN))
        {
            scaled_round(ax, ay, dx, dy);
            return;
        }
        if (!length && !radius)
        {
            return;
        }
        double t = length ? ((x - ax) * dx + (y - ay) * dy) / length : 0;
        if (t < 0)
        {
            t = 0;
        }
        if (t > 1)
        {
            t = 1;
        }
        double ex = x - ax - t * dx, ey = y - ay - t * dy;
        double limit = radius ? radius : FillEdgeTolerance;
        if (ex * ex + ey * ey <= limit * limit)
        {
            edge = true;
        }
        if (!radius && ((ay <= y && by > y) || (by <= y && ay > y)))
        {
            double at = ax + (y - ay) * dx / dy;
            if (at > x)
            {
                winding += by > ay ? 1 : -1;
            }
        }
    }
};


/* Measure control-point distance from the finite endpoint segment, including cusps. */
double distance(double x, double y, double ax, double ay, double bx, double by)
{
    double dx = bx - ax, dy = by - ay, length = dx * dx + dy * dy;
    double t = length ? ((x - ax) * dx + (y - ay) * dy) / length : 0;
    if (t < 0)
    {
        t = 0;
    }
    if (t > 1)
    {
        t = 1;
    }
    dx = x - ax - t * dx;
    dy = y - ay - t * dy;
    return dx * dx + dy * dy;
}


/* Subdivide quadratic/cubic Beziers until their chord error is bounded or depth reaches 20. */
void curve(Query &query, const double *x, const double *y, unsigned degree, unsigned depth)
{
    if (!query.radius && !query.tracking)
    {
        double left = x[0], right = x[0], top = y[0], bottom = y[0];
        for (unsigned i = 1; i <= degree; ++i)
        {
            left = std::min(left, x[i]);
            right = std::max(right, x[i]);
            top = std::min(top, y[i]);
            bottom = std::max(bottom, y[i]);
        }
        /* EN: The control hull contains every chord used by the fill test.
         * Keep the boundary tolerance, and reject hulls clear of the rightward ray.
         * RU: Выпуклая оболочка контрольных точек содержит все хорды заливки.
         * Учесть допуск границы и отсеять оболочки вне луча вправо. */
        if (query.y < top - FillEdgeTolerance || query.y > bottom + FillEdgeTolerance ||
            query.x > right + FillEdgeTolerance)
        {
            return;
        }
        if (query.x < left - FillEdgeTolerance)
        {
            /* EN: Every crossing lies on the ray. Opposite crossings cancel
             * under both fill rules, leaving the half-open crossing of the endpoints.
             * RU: Все пересечения лежат на луче. В обоих правилах заливки
             * встречные пересечения сокращаются до полуоткрытого пересечения концов. */
            query.winding += (y[degree] > query.y ? 1 : 0) - (y[0] > query.y ? 1 : 0);
            return;
        }
    }
    bool flat = true;
    for (unsigned i = 1; i < degree; ++i)
    {
        if (distance(x[i], y[i], x[0], y[0], x[degree], y[degree]) > 0.00000001)
        {
            flat = false;
        }
    }
    if (flat || depth == 20)
    {
        query.line(x[0], y[0], x[degree], y[degree]);
        return;
    }
    double tx[4], ty[4], lx[4], ly[4], rx[4], ry[4];
    for (unsigned i = 0; i <= degree; ++i)
    {
        tx[i] = x[i];
        ty[i] = y[i];
    }
    lx[0] = tx[0];
    ly[0] = ty[0];
    rx[degree] = tx[degree];
    ry[degree] = ty[degree];
    for (unsigned level = 1; level <= degree; ++level)
    {
        for (unsigned i = 0; i <= degree - level; ++i)
        {
            tx[i] = (tx[i] + tx[i + 1]) / 2;
            ty[i] = (ty[i] + ty[i + 1]) / 2;
        }
        lx[level] = tx[0];
        ly[level] = ty[0];
        rx[degree - level] = tx[degree - level];
        ry[degree - level] = ty[degree - level];
    }
    curve(query, lx, ly, degree, depth + 1);
    curve(query, rx, ry, degree, depth + 1);
}
} // namespace
