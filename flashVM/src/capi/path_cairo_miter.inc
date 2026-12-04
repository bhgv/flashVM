/* Copyright (c) 2026 bhgv
 * EN: Complete selected stroke joints and caps on Cairo surfaces.
 * RU: Достроить выбранные угловые соединения и торцы штрихов на Cairo.
 */
#include "../render/stroke_miter.hpp"


/* EN: Track endpoints and unit tangents of one flattened Cairo subpath.
 * RU: Хранить крайние точки и единичные касательные одной ломаной Cairo. */
struct CairoStrokeContour
{
    double start_x;  /* Horizontal start. */
    double start_y;  /* Vertical start. */
    double x;        /* Current horizontal endpoint. */
    double y;        /* Current vertical endpoint. */
    double first_x;  /* Horizontal component of the first tangent. */
    double first_y;  /* Vertical component of the first tangent. */
    double last_x;   /* Horizontal component of the incoming tangent. */
    double last_y;   /* Vertical component of the incoming tangent. */
    bool has_line;  /* A nondegenerate line has established a tangent. */
};


/* EN: Add the region beyond the bevel at (x,y) in the active alpha group.
 * Unit tangents give the incoming (ux,uy) and outgoing (vx,vy) directions.
 * RU: Добавить область за скосом в (x,y) в активную группу покрытия.
 * Единичные касательные задают вход (ux,uy) и выход (vx,vy). */
static void cairo_miter_wedge(cairo_t *cr, double x, double y,
    double ux, double uy, double vx, double vy, double radius, double limit)
{
    fvm_stroke::Miter join;
    if (fvm_stroke::clipped_miter(x, y, ux, uy, vx, vy, radius, limit, join))
    {
        cairo_move_to(cr, join.bx, join.by);
        cairo_line_to(cr, join.mx, join.my);
        cairo_line_to(cr, join.nx, join.ny);
        cairo_line_to(cr, join.cx, join.cy);
        cairo_close_path(cr);
        cairo_fill(cr);
    }
}


/* EN: Extend the contour to (x,y) and add a join when both tangents exist.
 * RU: Продлить ломаную до (x,y) и добавить соединение при наличии касательных. */
static void cairo_stroke_line(cairo_t *cr, CairoStrokeContour &contour,
    double x, double y, double radius, double limit, bool miter)
{
    const double dx = x - contour.x;
    const double dy = y - contour.y;
    const double distance = std::sqrt(dx * dx + dy * dy);
    if (!distance)
    {
        return;
    }
    const double ux = dx / distance;
    const double uy = dy / distance;
    if (contour.has_line && miter)
    {
        cairo_miter_wedge(cr, contour.x, contour.y, contour.last_x, contour.last_y, ux, uy, radius, limit);
    }
    else if (!contour.has_line)
    {
        contour.first_x = ux;
        contour.first_y = uy;
        contour.has_line = true;
    }
    contour.last_x = ux;
    contour.last_y = uy;
    contour.x = x;
    contour.y = y;
}


/* EN: Add a round or square cap at (x,y) with unit tangent (ux,uy) pointing inward.
 * RU: Добавить круглый или квадратный торец в (x,y) с касательной (ux,uy) внутрь. */
static void cairo_stroke_cap(cairo_t *cr, double x, double y, double ux, double uy, double radius, unsigned style)
{
    if (style == FVM_STROKE_CAP_BUTT)
    {
        return;
    }
    if (style == FVM_STROKE_CAP_SQUARE)
    {
        const double nx = -uy * radius;
        const double ny = ux * radius;
        const double dx = ux * radius;
        const double dy = uy * radius;
        cairo_move_to(cr, x + nx, y + ny);
        cairo_line_to(cr, x + nx - dx, y + ny - dy);
        cairo_line_to(cr, x - nx - dx, y - ny - dy);
        cairo_line_to(cr, x - nx, y - ny);
    }
    else
    {
        const double angle = std::atan2(ux, -uy);
        cairo_arc(cr, x, y, radius, angle, angle + std::acos(-1.0));
    }
    cairo_close_path(cr);
    cairo_fill(cr);
}


/* EN: Add both extensions of a valid open contour with the requested caps.
 * RU: Добавить оба выступа открытого контура с нужными формами торцов. */
static void cairo_stroke_caps(cairo_t *cr, const CairoStrokeContour &contour, double radius, FVM_StrokeCaps cap)
{
    if (contour.has_line && cap.start != cap.end)
    {
        cairo_stroke_cap(cr, contour.start_x, contour.start_y, contour.first_x, contour.first_y, radius, cap.start);
        cairo_stroke_cap(cr, contour.x, contour.y, -contour.last_x, -contour.last_y, radius, cap.end);
    }
}


/* EN: Stroke the current path with configured width and color. Augment the
 * body with optional clipped joins and independent caps before applying color.
 * RU: Обвести текущий путь с заданной толщиной и цветом. Достроить углы и
 * отдельные торцы перед окрашиванием покрытия. Вернуть статус Cairo. */
static cairo_status_t cairo_stroke_selected(cairo_t *cr, double radius, double limit, bool miter, FVM_StrokeCaps cap)
{
    cairo_path_t *flat = cairo_copy_path_flat(cr);
    const cairo_status_t path_status = flat->status;
    if (path_status != CAIRO_STATUS_SUCCESS)
    {
        cairo_path_destroy(flat);
        return path_status;
    }
    cairo_push_group_with_content(cr, CAIRO_CONTENT_ALPHA);
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_set_operator(cr, CAIRO_OPERATOR_ADD);
    cairo_stroke(cr);

    CairoStrokeContour contour = {0, 0, 0, 0, 0, 0, 0, 0, false};
    for (int i = 0; i < flat->num_data; i += flat->data[i].header.length)
    {
        const cairo_path_data_t *part = flat->data + i;
        if (part->header.type == CAIRO_PATH_MOVE_TO)
        {
            cairo_stroke_caps(cr, contour, radius, cap);
            contour.start_x = contour.x = part[1].point.x;
            contour.start_y = contour.y = part[1].point.y;
            contour.has_line = false;
        }
        else if (part->header.type == CAIRO_PATH_LINE_TO)
        {
            cairo_stroke_line(cr, contour, part[1].point.x, part[1].point.y, radius, limit, miter);
        }
        else if (part->header.type == CAIRO_PATH_CLOSE_PATH && contour.has_line)
        {
            if (miter)
            {
                cairo_stroke_line(cr, contour, contour.start_x, contour.start_y, radius, limit, miter);
                cairo_miter_wedge(cr, contour.start_x, contour.start_y, contour.last_x, contour.last_y,
                    contour.first_x, contour.first_y, radius, limit);
            }
            contour.has_line = false;
        }
    }
    cairo_stroke_caps(cr, contour, radius, cap);
    cairo_path_destroy(flat);
    cairo_pattern_t *coverage = cairo_pop_group(cr);
    cairo_mask(cr, coverage);
    cairo_pattern_destroy(coverage);
    return cairo_status(cr);
}
