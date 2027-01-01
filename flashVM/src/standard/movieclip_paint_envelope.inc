/* Copyright (c) 2027 bhgv
 * EN: Decode path styles and accumulate painted bounds.
 * RU: Разобрать стили путей и вычислить границы рисунка.
 */


#include "movieclip_path_decode.inc"


/* EN: Restore own stroke scalars from part. Missing end cap inherits the start.
 * RU: Прочитать числовые параметры штриха из part. Отсутствующий конец наследует начало. */
FVM_Result stroke_selectors(FVM_Object *part, FVM_StrokeCaps &cap, unsigned &join, double &miter_limit,
    unsigned &scale_mode, unsigned &pixel_hinting)
{
    const char *style_names[] = {"lineCap", "lineEndCap", "lineJoin", "lineScaleMode", "linePixelHinting"};
    unsigned *style_values[] = {&cap.start, &cap.end, &join, &scale_mode, &pixel_hinting};
    const unsigned style_limits[] = {FVM_STROKE_CAP_SQUARE, FVM_STROKE_CAP_SQUARE, FVM_STROKE_JOIN_MITER,
        FVM_STROKE_SCALE_NONE, 1};
    for (unsigned style = 0; style < sizeof(style_values) / sizeof(style_values[0]); ++style)
    {
        Properties::iterator entry = part->properties.find(style_names[style]);
        if (entry == part->properties.end())
        {
            if (style_values[style] == &cap.end)
            {
                cap.end = cap.start;
            }
            continue;
        }
        const FVM_Value &value = entry->second;
        if (value.type != FVM_VALUE_NUMBER || !(value.number >= 0 && value.number <= style_limits[style]) ||
            value.number != std::floor(value.number))
        {
            return FVM_INVALID_ARGUMENT;
        }
        *style_values[style] = (unsigned)value.number;
    }
    if (join == FVM_STROKE_JOIN_MITER)
    {
        const Properties::const_iterator entry = part->properties.find("lineMiterLimit");
        if (entry != part->properties.end())
        {
            const FVM_Value &value = entry->second;
            if (value.type != FVM_VALUE_NUMBER || !(value.number >= FVM_STROKE_MITER_MIN_LIMIT &&
                value.number <= FVM_STROKE_MITER_MAX_LIMIT))
            {
                return FVM_INVALID_ARGUMENT;
            }
            miter_limit = value.number;
        }
    }
    return FVM_OK;
}

#include "stroke_hint.inc"

/* EN: Extend an existing envelope or initialize it from the first contributing shape.
 * RU: Расширить границы или инициализировать их по первой фигуре. */
void include_bounds(FVM_PathBounds &out, bool &any, const FVM_PathBounds &part)
{
    if (!any)
    {
        out = part;
        any = true;
        return;
    }
    if (part.x_min < out.x_min)
    {
        out.x_min = part.x_min;
    }
    if (part.y_min < out.y_min)
    {
        out.y_min = part.y_min;
    }
    if (part.x_max > out.x_max)
    {
        out.x_max = part.x_max;
    }
    if (part.y_max > out.y_max)
    {
        out.y_max = part.y_max;
    }
}


/* EN: Project all four corners of an authored axis-aligned envelope.
 * RU: Преобразовать четыре угла авторского прямоугольника. */
FVM_PathBounds project_box(const FVM_PathBounds &box, const FVM_Affine &matrix)
{
    const FVM_PathBounds projected = {
        matrix.x0 + matrix.xx * (matrix.xx < 0 ? box.x_max : box.x_min) +
            matrix.xy * (matrix.xy < 0 ? box.y_max : box.y_min),
        matrix.y0 + matrix.yx * (matrix.yx < 0 ? box.x_max : box.x_min) +
            matrix.yy * (matrix.yy < 0 ? box.y_max : box.y_min),
        matrix.x0 + matrix.xx * (matrix.xx < 0 ? box.x_min : box.x_max) +
            matrix.xy * (matrix.xy < 0 ? box.y_min : box.y_max),
        matrix.y0 + matrix.yx * (matrix.yx < 0 ? box.x_min : box.x_max) +
            matrix.yy * (matrix.yy < 0 ? box.y_min : box.y_max)};
    return projected;
}


/* EN: Add a local rectangle's projection, excluding wholly hidden geometry.
 * A crossed eye plane is an error; do not silently underestimate its extent.
 * RU: Добавить проекцию локального прямоугольника без полностью скрытой
 * геометрии. Пересечение глаза — ошибка, не занижать его границы молча. */
FVM_Result include_spatial_box(const FVM_Scene3DMatrix &world, const FVM_Scene3DCamera &camera,
                               const FVM_PathBounds &box, FVM_PathBounds &out, bool &any)
{
    FVM_PathBounds stage;
    const FVM_Result result = fvm_scene3d_project_bounds(&world, &camera, &box, &stage);
    if (result == FVM_NOT_FOUND)
    {
        return FVM_OK;
    }
    if (result == FVM_OK)
    {
        include_bounds(out, any, stage);
    }
    return result;
}


/* Collect stable geometry snapshots in world space or an accumulated parent-space transform.
 * SWF 8 script queries can keep one local envelope per clip before projecting it. */
FVM_Result bounds(FVM_Context *c,
                  FVM_Object *o,
                  const FVM_Affine &target,
                  bool stroke,
                  FVM_PathBounds &out,
                  bool &any,
                  unsigned int depth,
                  bool parent_space = false,
                  bool transform_self = true,
                  bool authored_box = false,
                  bool spatial_stage = false)
{
    if (depth > FVM_MOVIECLIP_GEOMETRY_MAX_DEPTH || (spatial_stage && (!o || o->owner != c)))
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] Matrix/style callbacks cannot collect detached nodes retained by native snapshots. */
    FVM_NativeCallGuard native(c);
    FVM_Object *data = 0, *paths = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "paths", paths);
    if (r != FVM_OK)
    {
        return r;
    }
    r = private_object(data, "children", children);
    if (r != FVM_OK)
    {
        return r;
    }
    if (spatial_stage && (data->owner != c || paths->owner != c || children->owner != c))
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* Capture traversal order before replaceable transform getters can mutate the display list. */
    Slots path_snapshot = paths->indexed;
    Slots child_snapshot = children->indexed;
    FVM_Scene3DMatrix spatial_world;
    FVM_Scene3DCamera camera;
    bool projected = false;
    if (spatial_stage)
    {
        r = fvm_scene3d_clip_projection_state(c, o, 1, &spatial_world, &camera);
        projected = r == FVM_OK;
        if (r != FVM_OK && r != FVM_NOT_FOUND)
        {
            return r;
        }
        r = FVM_OK;
    }
    FVM_Affine world;
    if (transform_self && !projected)
    {
        r = parent_space ? visual_matrix(c, o, world) : matrix(c, o, world);
    }
    else
    {
        world = identity();
    }
    if (r != FVM_OK)
    {
        return r;
    }
    world = multiply(target, world);
    double scroll[4];
    if (fvm_movieclip_viewport::rectangle(*data, scroll))
    {
        if (scroll[2] > 0 && scroll[3] > 0)
        {
            const FVM_PathBounds box = {scroll[0], scroll[1], scroll[0] + scroll[2], scroll[1] + scroll[3]};
            if (projected)
            {
                return include_spatial_box(spatial_world, camera, box, out, any);
            }
            include_bounds(out, any, project_box(box, world));
        }
        return FVM_OK;
    }

    /* EN: An axis-aligned nonuniform transform projects the authored envelope.
     * RU: При неравномерном масштабе по осям преобразуются авторские границы. */
    const bool project_authored = !authored_box && stroke && !world.xy && !world.yx && world.xx && world.yy &&
        std::fabs(world.xx) != std::fabs(world.yy);
    FVM_PathBounds local;
    bool populated = false;
    FVM_PathBounds &destination = authored_box ? local : out;
    bool &present = authored_box ? populated : any;
    if (data->properties.find("avm2_video_bounds") != data->properties.end())
    {
        FVM_Object *symbol = 0;
        unsigned long width = 0, height = 0;
        if (private_object(data, "scene_symbol", symbol) == FVM_OK &&
            integer_field(symbol, "video_width", FVM_VIDEO_MAX_EXTENT, width) == FVM_OK &&
            integer_field(symbol, "video_height", FVM_VIDEO_MAX_EXTENT, height) == FVM_OK)
        {
            const FVM_PathBounds video = {0, 0, static_cast<double>(width), static_cast<double>(height)};
            if (projected)
            {
                r = include_spatial_box(spatial_world, camera, video, destination, present);
                if (r != FVM_OK)
                {
                    return r;
                }
            }
            else
            {
                include_bounds(destination, present, authored_box ? video : project_box(video, world));
            }
        }
    }
    for (Slots::iterator i = path_snapshot.begin(); i != path_snapshot.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Path *p = 0;
        bool project_bounds = project_authored;
        r = path(c, i->second.object, authored_box || project_bounds ? identity() : world, &p);
        if (r != FVM_OK)
        {
            return r;
        }


        OwnedPath ownership(p);
        FVM_PathBounds b;
        r = fvm_path_bounds(p, &b);
        size_t count = fvm_path_count(p);
        if (r != FVM_OK)
        {
            return r;
        }
        if (!count)
        {
            continue;
        }
        FVM_Value line;
        if (stroke && field(i->second.object, "stroke", line) == FVM_OK && line.number)
        {
            double width = 0;
            r = numeric(c, i->second.object, "width", width);
            if (r != FVM_OK)
            {
                return r;
            }
            if (authored_box && !width)
            {
                include_bounds(destination, present, b); /* Flash measures the authored centerline of a hairline. */
                continue;
            }
            if (project_bounds && !width)
            {
                /* EN: Hairlines still use the one-pixel envelope in the target space.
                 * RU: Тонкая линия сохраняет границы в один пиксель целевых координат. */
                r = fvm_path_transform(p, &world);
                if (r == FVM_OK)
                {
                    r = fvm_path_bounds(p, &b);
                }
                if (r != FVM_OK)
                {
                    return r;
                }
                project_bounds = false;
            }
            FVM_StrokeCaps cap;
            unsigned join = FVM_STROKE_JOIN_ROUND;
            double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT;
            unsigned scale_mode = FVM_STROKE_SCALE_NORMAL;
            unsigned pixel_hinting = 0;
            r = stroke_selectors(i->second.object, cap, join, miter_limit, scale_mode, pixel_hinting);
            if (r != FVM_OK)
            {
                return r;
            }
            double scale = 1;
            if (!authored_box && !project_bounds && width)
            {
                const double x_scale = vector_length(world.xx, world.yx);
                const double y_scale = vector_length(world.xy, world.yy);
                scale = x_scale > y_scale ? x_scale : y_scale;
            }
            const double effective = width ? width * scale : 1;
            FVM_PathBounds selected_bounds;
            int has_segments = 0;
            {
                if (!(width >= 0 && effective >= 0))
                {
                    return FVM_INVALID_ARGUMENT;
                }
                if (effective > 0)
                {
                    r = fvm_path_stroke_bounds_style(p, effective, cap, join, &selected_bounds, &has_segments, miter_limit);
                }
                else
                {
                    std::memset(&selected_bounds, 0, sizeof(selected_bounds));
                    r = FVM_OK;
                }
                if (r != FVM_OK && r != FVM_UNSUPPORTED)
                {
                    return r;
                }
            }
            if (r == FVM_OK)
            {
                FVM_Value fill;
                bool filled = field(i->second.object, "fill", fill) == FVM_OK && fill.number;
                if (!has_segments && !filled)
                {
                    continue;
                }
                if (!filled)
                {
                    b = selected_bounds;
                }
                else if (has_segments)
                {
                    if (selected_bounds.x_min < b.x_min)
                    {
                        b.x_min = selected_bounds.x_min;
                    }
                    if (selected_bounds.y_min < b.y_min)
                    {
                        b.y_min = selected_bounds.y_min;
                    }
                    if (selected_bounds.x_max > b.x_max)
                    {
                        b.x_max = selected_bounds.x_max;
                    }
                    if (selected_bounds.y_max > b.y_max)
                    {
                        b.y_max = selected_bounds.y_max;
                    }
                }
            }
            else
            {
                /* Curves retain a conservative envelope for both caps and miters. */
                const double radius = effective / 2 * fvm_stroke_extent_factor(cap, join, miter_limit);
                b.x_min -= radius;
                b.y_min -= radius;
                b.x_max += radius;
                b.y_max += radius;
                r = FVM_OK;
            }
        }
        if (project_bounds)
        {
            b = project_box(b, world);
        }
        if (projected)
        {
            /* EN: Bound each plane's local envelope before visiting another Z.
             * This is conservative for an arbitrary curved contour.
             * RU: Ограничить локальный прямоугольник каждой плоскости до обхода
             * другой глубины. Для произвольного кривого контура это оценка сверху. */
            r = include_spatial_box(spatial_world, camera, b, destination, present);
            if (r != FVM_OK)
            {
                return r;
            }
        }
        else
        {
            include_bounds(destination, present, b);
        }
    }
    for (Slots::iterator i = child_snapshot.begin(); i != child_snapshot.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const FVM_Affine child_space = parent_space ? world : target;
        r = bounds(c, i->second.object, authored_box ? identity() : child_space,
            stroke, destination, present, depth + 1, parent_space || authored_box, true, authored_box, spatial_stage);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (authored_box && populated)
    {
        include_bounds(out, any, project_box(local, world));
    }
    return FVM_OK;
}
