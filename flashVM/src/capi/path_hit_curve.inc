/* Copyright (c) 2026 bhgv
 * EN: Prune Bézier hit-test branches before evaluating chords.
 * RU: Отсечение ветвей Безье при проверке попадания до вычисления хорд.
 */
#define FVM_PATH_HIT_CHORD_ERROR_SQUARED 0.00000001 /* Squared control-point tolerance. / Квадрат допуска контрольной точки. */
#define FVM_PATH_HIT_MAX_SPLITS 20U /* Existing maximum fallback depth. / Предельная глубина дробления. */

namespace
{


/* EN: Return squared distance to the finite chord for a control point (x,y).
 * RU: Вернуть квадрат расстояния от точки (x,y) до конечной хорды. */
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


/* EN: Compare the query with the band parallel to the endpoint chord that contains all controls.
 * At a fixed query Y, this also orders the full crossing interval relative to the query X.
 * Return 0 when the tolerance band cannot disambiguate; otherwise return the side of the query.
 * RU: Сравнить точку с полосой вдоль хорды, содержащей все контрольные точки.
 * На заданном Y это упорядочивает весь интервал пересечений относительно X запроса.
 * Вернуть 0 внутри допуска, иначе вернуть сторону точки. */
int curve_side(const Query &query, const double *x, const double *y, unsigned degree, double padding)
{
    const double dx = x[degree] - x[0];
    const double dy = y[degree] - y[0];
    const double margin = padding * (std::fabs(dx) + std::fabs(dy));
    const double point = dx * (query.y - y[0]) - dy * (query.x - x[0]);
    if (point >= -margin && point <= margin)
    {
        return 0;
    }
    double bound = 0;
    for (unsigned i = 1; i < degree; ++i)
    {
        const double control = dx * (y[i] - y[0]) - dy * (x[i] - x[0]);
        bound = point > 0 ? std::max(bound, control) : std::min(bound, control);
    }
    if (point > 0)
    {
        return point > bound + margin ? 1 : 0;
    }
    return point < bound - margin ? -1 : 0;
}


/* EN: Resolve an entire branch using its control hull. Fill contributes a half-open
 * crossing when the hull is wholly ahead of the ray origin. A remote stroke branch
 * contributes no bodies, including its endpoint joins or caps.
 * RU: Решить ветвь по оболочке контрольных точек. Заливка учитывает полуоткрытое
 * пересечение, если оболочка лежит целиком впереди начала луча. Далёкая ветвь
 * обводки не даёт попадания ни в тело, ни в торцы или стыки. */
bool resolve_curve(Query &query, const double *x, const double *y, unsigned degree)
{
    double left = x[0], right = x[0], top = y[0], bottom = y[0];
    for (unsigned i = 1; i <= degree; ++i)
    {
        left = std::min(left, x[i]);
        right = std::max(right, x[i]);
        top = std::min(top, y[i]);
        bottom = std::max(bottom, y[i]);
    }
    /* EN: Leave an extra edge tolerance for rounding in the oblique band test.
     * RU: Добавить запас на округление при сравнении с наклонной полосой. */
    const double guard = 2 * FillEdgeTolerance;
    if (query.radius)
    {
        const double pad = query.stroke_pad + guard;
        if (query.x < left - pad || query.x > right + pad || query.y < top - pad || query.y > bottom + pad ||
            curve_side(query, x, y, degree, pad))
        {
            query.skip_stroke();
            return true;
        }
        return false;
    }
    if (query.y < top - FillEdgeTolerance || query.y > bottom + FillEdgeTolerance ||
        query.x > right + FillEdgeTolerance)
    {
        return true;
    }
    const int side = y[0] != y[degree] ? curve_side(query, x, y, degree, guard) : 0;
    if (query.x < left - FillEdgeTolerance || side == (y[degree] > y[0] ? 1 : -1))
    {
        /* EN: With all intersections on the ray, opposite crossings cancel.
         * RU: Когда все пересечения на луче, встречные пересечения сокращаются. */
        query.winding += (y[degree] > query.y ? 1 : 0) - (y[0] > query.y ? 1 : 0);
        return true;
    }
    return side != 0;
}


/* EN: Visit only unresolved parts of a quadratic or cubic. depth bounds the existing chord fallback.
 * RU: Посещать только неразрешённые части квадратичной или кубической кривой. depth ограничивает дробление. */
void curve(Query &query, const double *x, const double *y, unsigned degree, unsigned depth)
{
    if (!query.tracking && (query.edge || resolve_curve(query, x, y, degree)))
    {
        return;
    }
    bool flat = true;
    for (unsigned i = 1; i < degree; ++i)
    {
        if (distance(x[i], y[i], x[0], y[0], x[degree], y[degree]) > FVM_PATH_HIT_CHORD_ERROR_SQUARED)
        {
            flat = false;
        }
    }
    if (flat || depth == FVM_PATH_HIT_MAX_SPLITS)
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
