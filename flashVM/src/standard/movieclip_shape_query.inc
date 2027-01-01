/* Copyright (c) 2027 bhgv
 * EN: Test painted geometry and object overlaps.
 * RU: Проверять попадание в рисунок и пересечение объектов.
 */


/* [GC:] EN: Test paint at a world point under the caller's barrier. own_only clips
 * the test to o's paint. silhouette ignores strokes. masked and sibling_masks
 * apply the stored masks to descendants. depth bounds recursion and yes records a hit.
 * spatial opts into per-node projection; the default is the original affine path.
 * RU: Проверить контуры в мировой точке под барьером. own_only ограничивает
 * проверку контурами o. silhouette исключает обводку. masked и sibling_masks
 * применяют маски к потомкам. depth ограничивает обход, yes отмечает попадание.
 * spatial включает проекцию каждого узла; по умолчанию прежний affine-путь. */
FVM_Result shape_hit(FVM_Context *c, FVM_Object *o, double x, double y, bool &yes, unsigned depth,
    bool silhouette = false, bool masked = false, bool sibling_masks = false, bool own_only = false,
    bool spatial = false)
{
    if (depth > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH || (spatial && (!o || o->owner != c)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *data = 0, *paths = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r == FVM_OK)
    {
        r = private_object(data, "paths", paths);
    }
    if (r == FVM_OK && !own_only)
    {
        r = private_object(data, "children", children);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    if (spatial && (data->owner != c || paths->owner != c || (children && children->owner != c)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (own_only && paths->indexed.empty())
    {
        return FVM_OK;
    }
    if (masked && depth)
    {
        bool allowed = false;
        r = sibling_masks ? fvm_movieclip_point_in_masks(c, o, x, y, allowed, spatial) :
            fvm_movieclip_script_mask_hit(c, o, x, y, allowed, spatial);
        if (r != FVM_OK || !allowed)
        {
            return r;
        }
    }
    if (silhouette && depth)
    {
        double visible = 0;
        r = numeric(c, o, "_visible", visible);
        if (r != FVM_OK || !visible)
        {
            return r;
        }
    }
    bool projected = false, point_visible = true;
    FVM_Scene3DMatrix spatial_world;
    FVM_Scene3DCamera spatial_camera;
    double px = x, py = y;
    if (spatial)
    {
        r = spatial_shape_point(c, o, x, y, projected, point_visible, px, py, &spatial_world, &spatial_camera);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (projected)
    {
        double rect[4];
        if (fvm_movieclip_viewport::rectangle(*data, rect) &&
            (!point_visible || !viewport_contains(rect, px, py)))
        {
            return FVM_OK;
        }
    }
    else
    {
        bool visible = false;
        r = fvm_movieclip_viewport_hit(c, o, data, x, y, visible);
        if (r != FVM_OK || !visible)
        {
            return r;
        }
        r = fvm_movieclip_grid_point(c, o, x, y);
        if (r != FVM_OK)
        {
            return r;
        }
        px = x;
        py = y;
    }
    if (own_only && point_visible && plain_paint_miss(c, o, *paths, px, py, projected))
    {
        return FVM_OK;
    }
    /* [GC:] Native barriers protect the copied geometry edges even if display getters mutate them.
     */
    Slots paints = paths->indexed;
    Slots descendants;
    if (children)
    {
        descendants = children->indexed;
    }
    FVM_Affine world = identity();
    if (!projected)
    {
        r = matrix(c, o, world);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    for (Slots::iterator i = paints.begin(); (point_visible || !silhouette) && i != paints.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *paint = i->second.object;
        double fill = 0, stroke = 0, width = 0;
        r = numeric(c, paint, "fill", fill);
        if (r == FVM_OK)
        {
            r = numeric(c, paint, "stroke", stroke);
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (!fill && !stroke)
        {
            continue;
        }
        if (point_visible && paint_hull_misses(*paint, world, px, py, fill != 0, stroke && !silhouette, projected))
        {
            continue;
        }
        FVM_Path *geometry = 0;
        r = path(c, paint, world, &geometry);
        if (r != FVM_OK)
        {
            return r;
        }


        OwnedPath ownership(geometry);
        int hit = 0;
        FVM_Value rule;
        int even_odd = field(paint, "even_odd", rule) == FVM_OK && rule.number ? 1 : 0;
        if (fill && point_visible)
        {
            r = fvm_path_hit_test(geometry, px, py, 0, even_odd, &hit);
        }
        if (r == FVM_OK && !hit && stroke && !silhouette)
        {
            r = numeric(c, paint, "width", width);
            FVM_StrokeCaps cap;
            unsigned join = FVM_STROKE_JOIN_ROUND;
            double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT;
            unsigned scale_mode = FVM_STROKE_SCALE_NORMAL;
            unsigned pixel_hinting = 0;
            if (r == FVM_OK)
            {
                r = stroke_selectors(paint, cap, join, miter_limit, scale_mode, pixel_hinting);
            }
            if (r == FVM_OK)
            {
                /* EN: A normal stroke lives in the same local plane as its fill.
                 * Unhinted screen widths use the shared projected coverage.
                 * Partial axis scaling and pixel hinting retain the affine path.
                 * RU: Обычная обводка лежит в той же плоскости, что и заливка.
                 * Экранные ширины без hinting используют общую проекцию покрытия.
                 * Частичное масштабирование и pixelHinting сохраняют affine-путь. */
                if (projected && !pixel_hinting &&
                    (width == 0 || scale_mode == FVM_STROKE_SCALE_NONE) && width >= 0)
                {
                    r = spatial_screen_stroke_hit(spatial_world, spatial_camera, geometry,
                        width == 0 ? 1 : width, cap, join, miter_limit, x, y, hit);
                }
                else if (!point_visible)
                {
                    /* EN: Hidden local geometry has no local/affine hit.
                     * RU: Скрытая локальная геометрия не имеет local/affine-попадания. */
                }
                else if (projected && (scale_mode != FVM_STROKE_SCALE_NORMAL || pixel_hinting || width == 0))
                {
                    FVM_Affine affine;
                    r = matrix(c, o, affine);
                    FVM_Path *legacy = 0;
                    if (r == FVM_OK)
                    {
                        r = path(c, paint, affine, &legacy);
                    }
                    OwnedPath retained(legacy);
                    if (r == FVM_OK)
                    {
                        r = stroke_hit(legacy, affine, width, even_odd, cap, join, miter_limit,
                            scale_mode, pixel_hinting, x, y, hit);
                    }
                }
                else
                {
                    r = stroke_hit(geometry, world, width, even_odd, cap, join, miter_limit,
                        scale_mode, pixel_hinting, px, py, hit);
                }
            }
        }
        if (r != FVM_OK)
        {
            return r;
        }
        if (hit)
        {
            yes = true;
            return FVM_OK;
        }
    }
    bool authored_masks = false;
    if (masked)
    {
        for (Slots::const_iterator i = descendants.begin(); i != descendants.end(); ++i)
        {
            FVM_Object *child_data = 0;
            if (i->second.type == FVM_VALUE_OBJECT && state(i->second.object, child_data) == FVM_OK &&
                child_data->properties.find("clip_depth") != child_data->properties.end())
            {
                authored_masks = true;
                break;
            }
        }
    }
    for (Slots::iterator i = descendants.begin(); i != descendants.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        r = shape_hit(c, i->second.object, x, y, yes, depth + 1, silhouette, masked, authored_masks, false, spatial);
        if (r != FVM_OK || yes)
        {
            return r;
        }
    }
    return FVM_OK;
}


/* Apply ActionScript truthiness to the optional shape flag without invoking user code. */
bool shape_flag(const FVM_Value &value)
{
    if (value.type == FVM_VALUE_BOOLEAN)
    {
        return value.boolean != 0;
    }
    if (value.type == FVM_VALUE_NUMBER)
    {
        return value.number != 0 && value.number == value.number;
    }
    if (value.type == FVM_VALUE_STRING)
    {
        return fvm_string_size(value) != 0;
    }
    return value.type == FVM_VALUE_OBJECT;
}


/* Test native geometry; loaded point coordinates belong to the unlocked root space. */
FVM_Result hit(FVM_Context *c, FVM_Object *o, unsigned int n, const FVM_Value *a, FVM_Value *out, void *)
{
    FVM_PathBounds b;
    std::memset(&b, 0, sizeof(b));

    /* Initialization / Инициализация локального состояния. */
    bool any = false;
    bool object_form = n == FVM_MOVIECLIP_HIT_OBJECT_ARGUMENTS &&
                       (c->swf_loaded || a[FVM_MOVIECLIP_HIT_OBJECT_INDEX].type == FVM_VALUE_OBJECT);
    FVM_Result r = FVM_OK;
    if (!c->swf_loaded)
    {
        r = bounds(c, o, identity(), true, b, any, 0);
    }
    else
    { /* Reject a borrowed nonclip receiver before any argument can run script. */
        FVM_Object *data = 0;
        r = state(o, data);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    bool yes = false;
    if (object_form)
    {
        FVM_Value target = a[FVM_MOVIECLIP_HIT_OBJECT_INDEX];
        if (c->swf_loaded)
        {
            r = fvm_exec_resolve_clip(c, o, &target, 0, &target);
            if (r != FVM_OK)
            {
                return r;
            }
            if (target.type != FVM_VALUE_OBJECT)
            {
                fvm_value_boolean(out, false);
                return FVM_OK;
            }
            return fvm_exec_clip_hit_object(c, o, target.object, out);
        }
        FVM_PathBounds other;
        std::memset(&other, 0, sizeof(other));
        bool has = false;
        r = bounds(c, target.object, identity(), true, other, has, 0);
        if (r != FVM_OK)
        {
            return r;
        }
        yes = any && has && b.x_min <= other.x_max && other.x_min <= b.x_max && b.y_min <= other.y_max &&
              other.y_min <= b.y_max;
    }
    else
    {
        if (n < FVM_MOVIECLIP_HIT_POINT_ARGUMENTS)
        {
            if (!c->swf_loaded)
            {
                return FVM_INVALID_ARGUMENT;
            }
            fvm_value_boolean(out, false);
            return FVM_OK;
        }
        bool shape = n > FVM_MOVIECLIP_HIT_SHAPE_INDEX && shape_flag(a[FVM_MOVIECLIP_HIT_SHAPE_INDEX]);
        double x = 0, y = 0;
        r = args(c, n, a, FVM_MOVIECLIP_HIT_X_INDEX, 0, x);
        if (r != FVM_OK)
        {
            return r;
        }
        r = args(c, n, a, FVM_MOVIECLIP_HIT_Y_INDEX, 0, y);
        if (r != FVM_OK)
        {
            return r;
        }
        if (c->swf_loaded)
        {
            if (n > FVM_MOVIECLIP_HIT_SHAPE_INDEX)
            {
                FVM_Value flag;
                r = fvm_exec_to_boolean(c, a + FVM_MOVIECLIP_HIT_SHAPE_INDEX, &flag);
                if (r != FVM_OK)
                {
                    return r;
                }
                shape = flag.boolean != 0;
            }
            const double finite = std::numeric_limits<double>::max();
            if (!(x >= -finite && x <= finite && y >= -finite && y <= finite))
            {
                fvm_value_boolean(out, 0);
                return FVM_OK;
            }
            r = fvm_movieclip_hit_world_point(c, o, x, y);
            if (r != FVM_OK)
            {
                return r;
            }
            return fvm_exec_clip_hit_point(c, o, x, y, shape, out);
        }
        yes = any && x >= b.x_min && x <= b.x_max && y >= b.y_min && y <= b.y_max;
        if (shape)
        {
            if (!(x >= -FVM_MOVIECLIP_MAX_HIT_COORDINATE && x <= FVM_MOVIECLIP_MAX_HIT_COORDINATE &&
                  y >= -FVM_MOVIECLIP_MAX_HIT_COORDINATE && y <= FVM_MOVIECLIP_MAX_HIT_COORDINATE))
            {
                fvm_value_boolean(out, 0);
                return FVM_OK;
            }
            yes = false;
            r = fvm_movieclip_masked_shape_hit(c, o, x, y, yes);
            if (r != FVM_OK)
            {
                return r;
            }
        }
    }
    fvm_value_boolean(out, yes);
    return FVM_OK;
}
