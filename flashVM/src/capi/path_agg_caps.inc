/* Copyright (c) 2026 bhgv
 * EN: Complete each open AGG stroke contour with its individual caps.
 * RU: Достроить открытые штрихи AGG с учётом отдельных форм торцов.
 */


/* EN: Add the outward cap at endpoint, facing away from adjacent, to the same
 * nonzero-winding raster as the butt-ended body. Reuse AGG's arc approximation.
 * RU: Добавить внешний торец в endpoint от соседней точки adjacent в тот же
 * растр с ненулевым обходом. Использовать приближение дуги из AGG. */
static void agg_add_cap(agg::rasterizer_scanline_aa<> &raster, const agg::vertex_dist &endpoint,
    const agg::vertex_dist &adjacent, unsigned style, double width)
{
    if (style == FVM_STROKE_CAP_BUTT)
    {
        return;
    }
    const double length = agg::calc_distance(endpoint.x, endpoint.y, adjacent.x, adjacent.y);
    agg::pod_bvector<agg::point_d, 6> vertices;
    agg::math_stroke<agg::pod_bvector<agg::point_d, 6> > stroke;
    stroke.width(width);
    stroke.line_cap(style == FVM_STROKE_CAP_ROUND ? agg::round_cap : agg::square_cap);
    stroke.calc_cap(vertices, endpoint, adjacent, length);
    if (style == FVM_STROKE_CAP_SQUARE)
    {
        const double dx = (adjacent.y - endpoint.y) / length * (width / 2);
        const double dy = (adjacent.x - endpoint.x) / length * (width / 2);
        raster.move_to_d(endpoint.x - dx, endpoint.y + dy);
        for (unsigned index = 0; index < vertices.size(); ++index)
        {
            raster.line_to_d(vertices[index].x, vertices[index].y);
        }
        raster.line_to_d(endpoint.x + dx, endpoint.y - dy);
    }
    else
    {
        raster.move_to_d(vertices[0].x, vertices[0].y);
        for (unsigned index = 1; index < vertices.size(); ++index)
        {
            raster.line_to_d(vertices[index].x, vertices[index].y);
        }
    }
    raster.close_polygon();
}


/* EN: Find endpoint tangents in the same flattened source used to draw the body.
 * Add caps to raster only on open contours with a nonzero segment.
 * RU: Найти касательные в том же приближённом контуре, что и у тела штриха.
 * Добавить торцы в raster только для открытых контуров с ненулевым отрезком. */
static void agg_add_asymmetric_caps(agg::rasterizer_scanline_aa<> &raster,
    agg::conv_curve<agg::path_storage> &curves, FVM_StrokeCaps caps, double width)
{
    curves.rewind(0);
    agg::vertex_dist first(0, 0), second(0, 0), previous(0, 0), last(0, 0);
    bool have_point = false;
    bool have_edge = false;
    for (;;)
    {
        double x = 0;
        double y = 0;
        const unsigned command = curves.vertex(&x, &y);
        if (agg::is_next_poly(command))
        {
            if (have_edge && !agg::is_close(command))
            {
                agg_add_cap(raster, first, second, caps.start, width);
                agg_add_cap(raster, last, previous, caps.end, width);
            }
            if (agg::is_stop(command))
            {
                return;
            }
            have_point = false;
            have_edge = false;
        }
        if (agg::is_vertex(command))
        {
            if (!have_point)
            {
                first = last = agg::vertex_dist(x, y);
                have_point = true;
            }
            else if (agg::calc_distance(last.x, last.y, x, y) > agg::vertex_dist_epsilon)
            {
                previous = last;
                last = agg::vertex_dist(x, y);
                if (!have_edge)
                {
                    second = last;
                    have_edge = true;
                }
            }
        }
    }
}
