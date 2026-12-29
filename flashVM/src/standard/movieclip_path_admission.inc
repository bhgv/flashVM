/* Copyright (c) 2026 bhgv
 * EN: Reject bounded private paint before materializing its native outline.
 * RU: Отсечение внутренней краски по границам до сборки нативного контура.
 */


/* EN: Project the local hull into the coordinate space in which shape_hit will test it.
 * Return false when the path API could reject the matrix or a transformed coordinate.
 * RU: Перенести локальные границы в пространство проверки shape_hit.
 * Вернуть false, если API контура может отклонить матрицу или преобразованную координату. */
bool transformed_hit_hull(const FVM_PathBounds &local, const FVM_Affine &m, FVM_PathBounds &out)
{
    const double limit = FVM_PATH_GEOMETRY_MAX_COORDINATE;
    if (!fvm_path_affine_valid(&m))
    {
        return false;
    }
    out.x_min = m.xx * (m.xx < 0 ? local.x_max : local.x_min) + m.xy * (m.xy < 0 ? local.y_max : local.y_min) + m.x0;
    out.y_min = m.yx * (m.yx < 0 ? local.x_max : local.x_min) + m.yy * (m.yy < 0 ? local.y_max : local.y_min) + m.y0;
    out.x_max = m.xx * (m.xx < 0 ? local.x_min : local.x_max) + m.xy * (m.xy < 0 ? local.y_min : local.y_max) + m.x0;
    out.y_max = m.yx * (m.yx < 0 ? local.x_min : local.x_max) + m.yy * (m.yy < 0 ? local.y_min : local.y_max) + m.y0;
    return out.x_min >= -limit && out.y_min >= -limit && out.x_max <= limit && out.y_max <= limit;
}


/* EN: Compare the query (x,y) with the admitted hull expanded by pad in query-space units.
 * RU: Сравнить точку (x,y) с проверенными границами, расширенными на pad в координатах запроса. */
bool outside_hit_hull(const FVM_PathBounds &box, double x, double y, double pad)
{
    return x < box.x_min - pad || x > box.x_max + pad || y < box.y_min - pad || y > box.y_max + pad;
}


/* EN: Resolve a safe expansion for strokes evaluated in the same space as the fill.
 * Refer pixel-snapped strokes and projected screen widths to their existing exact paths.
 * RU: Найти безопасный вылет обводки в пространстве заливки. Экранные и привязанные
 * к пикселям обводки передать существующим точным проверкам. */
bool stroke_hull_padding(FVM_Object &paint, const FVM_Affine &world, bool projected, double &pad)
{
    FVM_Value width;
    FVM_StrokeCaps cap;
    unsigned join = FVM_STROKE_JOIN_ROUND, scale = FVM_STROKE_SCALE_NORMAL, hint = 0;
    double miter = FVM_STROKE_MITER_DEFAULT_LIMIT;
    if (field(&paint, "width", width) != FVM_OK || width.type != FVM_VALUE_NUMBER || !(width.number >= 0) ||
        stroke_selectors(&paint, cap, join, miter, scale, hint) != FVM_OK || hint ||
        (projected && (width.number == 0 || scale != FVM_STROKE_SCALE_NORMAL)))
    {
        return false;
    }
    const double effective = stroke_width(width.number, world, scale);
    if (!(effective >= 0 && effective <= FVM_PATH_GEOMETRY_MAX_STROKE_WIDTH))
    {
        return false;
    }
    pad += fvm_stroke::max_reach(effective / 2, cap, join, miter);
    return true;
}


/* EN: Reject one paint only after proving that every requested operation misses.
 * The owner supplies the same coordinates and affine as the exact hit path.
 * RU: Отсеять краску только после проверки всех запрошенных компонентов.
 * Владелец передаёт координаты и affine точного пути попадания. */
bool paint_hull_misses(FVM_Object &paint, const FVM_Affine &world, double x, double y,
    bool fill, bool stroke, bool projected)
{
    const double hit_limit = FVM_MOVIECLIP_MAX_HIT_COORDINATE;
    FVM_Object *commands = 0;
    if (!(x >= -hit_limit && x <= hit_limit && y >= -hit_limit && y <= hit_limit) ||
        private_object(&paint, "commands", commands) != FVM_OK || !commands || commands->owner != paint.owner ||
        commands->indexed.size() > FVM_PATH_GEOMETRY_MAX_COMMANDS)
    {
        return false;
    }
    const fvm_movieclip_path::Hull *hull = fvm_movieclip_path::retained_hull(*commands);
    FVM_PathBounds box;
    double pad = 2 * FVM_PATH_HIT_FILL_EDGE_TOLERANCE;
    if (!hull || !hull->valid || !hull->populated || !transformed_hit_hull(hull->box, world, box) ||
        (fill && !outside_hit_hull(box, x, y, pad)))
    {
        return false;
    }
    return !stroke || (stroke_hull_padding(paint, world, projected, pad) && outside_hit_hull(box, x, y, pad));
}
