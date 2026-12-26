/* Copyright (c) 2026 bhgv
 * EN: Draw one clip's own vector paints in their original painter order.
 * RU: Рисовать собственные контуры клипа в исходном порядке.
 */

/* [GC:] EN: Project the local coverage union, then use the same fill
 * compositor for solid, bitmap and gradient strokes. No clipping-generated
 * edge is stroked and no managed edge escapes the render barrier.
 * RU: Спроецировать локальное объединение покрытия, применить тот же
 * compositor заливок для сплошных, bitmap и gradient-обводок. Искусственные
 * рёбра отсечения не обводятся; ссылки остаются под барьером отрисовки. */
FVM_Result render_projective_stroke(FVM_Context *c, FVM_Object *part, const FVM_Path *local,
    const SpatialRender &projection, double width, bool screen_space, FVM_StrokeCaps cap, unsigned join,
    double limit, double rgb, double alpha, const ColorAffine &transform,
    FVM_RasterSurface *surface, FVM_RasterSurface *coverage, FVM_MoviePathSink sink,
    void *sink_data, FVM_MovieRaster *recording)
{
    OwnedPath outline(0), projected(0), centerline(0);
    FVM_Result r = FVM_OK;
    if (screen_space)
    {
        /* EN: Pad before clipping so visible viewport edges cannot manufacture
         * a cap. Near-depth cuts still terminate the visible centerline.
         * RU: Расширить viewport до отсечения: его видимые края не создают
         * торец. Отсечение по глубине завершает видимую ось. */
        const double pad = width * (limit / 2 + 1) + 2;
        FVM_PathBounds expanded = projection.viewport;
        expanded.x_min -= pad;
        expanded.y_min -= pad;
        expanded.x_max += pad;
        expanded.y_max += pad;
        r = fvm_scene3d_project_centerline_device(&projection.world, &projection.camera,
            &projection.device, local, &expanded, 1e-6, 0.125,
            FVM_SCENE3D_PROJECTED_PATH_MAX_WORK, &centerline.path);
        if (r == FVM_OK)
        {
            r = fvm_path_stroke_outline(centerline.path, width, cap.start, cap.end, join, limit,
                0.03125, FVM_PATH_STROKE_OUTLINE_MAX_WORK, &projected.path);
        }
    }
    else
    {
        r = fvm_path_stroke_outline(local, width, cap.start, cap.end, join, limit,
            0.03125, FVM_PATH_STROKE_OUTLINE_MAX_WORK, &outline.path);
        if (r == FVM_OK)
        {
            r = spatial_fill_path(projection, outline.path, &projected.path);
        }
    }
    if (r != FVM_OK || !fvm_path_count(projected.path))
    {
        return r;
    }

    const bool bitmap = part->properties.find("lineBitmap") != part->properties.end();
    const bool gradient = part->properties.find("lineGradient") != part->properties.end();
    const bool antialias = c->stage_quality != FVM_STAGE_QUALITY_LOW;
    if (bitmap || gradient)
    {
        FVM_ProjectivePaintMap map;
        r = fvm_projective_paint_map_prepare(&projection.world, &projection.camera,
            &projection.device, 1e-6, &map);
        if (r == FVM_NOT_FOUND)
        {
            return FVM_OK;
        }
        if (r != FVM_OK)
        {
            return r;
        }
        r = bitmap ? fvm_movieclip_bitmap_draw(c, part, identity(), projected.path, surface,
            transform.multiply, transform.add, 0, 0, cap, join, recording, limit, &map, true) :
            fvm_movieclip_gradient_draw(c, part, identity(), projected.path, surface,
            transform.multiply, transform.add, 0, 0, cap, join, recording, limit, &map, true);
    }
    else
    {
        const FVM_RasterColor solid = color(rgb, alpha, transform);
        r = sink ? sink(sink_data, projected.path, solid, 0, 0) :
            recording ? fvm_movie_raster_path(recording, projected.path, solid, 0, 0, antialias) :
            fvm_path_draw_quality(projected.path, surface, solid, 0, 0, antialias);
    }
    if (r == FVM_OK && coverage)
    {
        const FVM_RasterColor opaque = {255, 255, 255, 255};
        r = fvm_path_draw_quality(projected.path, coverage, opaque, 0, 0, antialias);
    }
    return r;
}


/* [GC:] EN: Replay paths through the selected surface, recording or sink. The caller
 * roots paths through its existing render barrier. World and color are copied inputs.
 * RU: Передать контуры в растр, запись или sink. Вызывающий удерживает paths
 * барьером отрисовки. World и цвет передаются как копии параметров. */
FVM_Result render_vector_paints(FVM_Context *c, FVM_Object *paths, const FVM_Affine &world,
    const ColorAffine &transform, FVM_RasterSurface *surface, FVM_RasterSurface *coverage,
    FVM_MoviePathSink sink, void *sink_data, FVM_MovieRaster *recording, bool silhouette,
    const SpatialRender *projection = 0)
{
    FVM_Result r = FVM_OK;
    for (Slots::iterator i = paths->indexed.begin(); i != paths->indexed.end(); ++i)
    {
        if (i->second.type != FVM_VALUE_OBJECT)
        {
            return FVM_INVALID_ARGUMENT;
        }
        FVM_Object *part = i->second.object;
        FVM_Path *p = 0;
        /* EN: Clip fills and normal-stroke coverage in their local plane.
         * Screen-space none/hairline use projected centerlines; other modes retain the affine fallback.
         * RU: Отсекать заливки и покрытие normal в их локальной плоскости.
         * None/hairline используют проекцию оси; остальные режимы сохраняют affine-путь. */
        const bool textured_mesh = part->properties.find("bitmap") != part->properties.end() &&
            part->properties.find("mesh") != part->properties.end();
        const bool spatial_fill = projection != 0;
        r = path(c, part, spatial_fill ? identity() : world, &p);
        if (r != FVM_OK)
        {
            return r;
        }


        OwnedPath ownership(p);
        if (sink && (part->properties.find("bitmap") != part->properties.end() ||
                     part->properties.find("gradient") != part->properties.end() ||
                     part->properties.find("lineBitmap") != part->properties.end() ||
                     part->properties.find("lineGradient") != part->properties.end()))
        {
            return FVM_UNSUPPORTED;
        }
        double fill = 0, stroke = 0, rgb = 0, a = 0, width = 0;
        r = numeric(c, part, "fill", fill);
        OwnedPath projected(0);
        if (r == FVM_OK && fill && spatial_fill)
        {
            r = spatial_fill_path(*projection, p, &projected.path);
        }
        const FVM_Path *fill_path = projected.path ? projected.path : p;
        if (r == FVM_OK && silhouette)
        {
            if (fill)
            {
                FVM_Value rule;
                const int even_odd = field(part, "even_odd", rule) == FVM_OK &&
                    rule.type == FVM_VALUE_NUMBER && rule.number != 0;
                const FVM_RasterColor opaque = {255, 255, 255, 255};
                r = fvm_movie_raster_path(recording, fill_path, opaque, 0, even_odd, c->stage_quality != FVM_STAGE_QUALITY_LOW);
            }
            if (r != FVM_OK)
            {
                return r;
            }
            continue;
        }
        if (r == FVM_OK)
        {
            r = numeric(c, part, "stroke", stroke);
        }
        if (r == FVM_OK && fill)
        {
            r = numeric(c, part, "rgb", rgb);
            if (r == FVM_OK)
            {
                r = numeric(c, part, "alpha", a);
            }
            if (r == FVM_OK)
            {
                FVM_Value rule;
                int even_odd =
                    field(part, "even_odd", rule) == FVM_OK && rule.type == FVM_VALUE_NUMBER && rule.number != 0;
                const bool textured = part->properties.find("bitmap") != part->properties.end();
                const bool mesh_paint = part->properties.find("mesh") != part->properties.end();
                const bool gradient_fill = part->properties.find("gradient") != part->properties.end();
                FVM_ProjectivePaintMap map;
                const FVM_ProjectivePaintMap *paint_map = 0;
                bool visible_paint = true;
                if (projection && !textured_mesh && (textured || gradient_fill))
                {
                    /* EN: Prepare one inverse map, copied into detached commands.
                     * RU: Подготовить одну обратную карту, копируемую в независимые команды. */
                    r = fvm_projective_paint_map_prepare(&projection->world,
                        &projection->camera, &projection->device, 1e-6, &map);
                    if (r == FVM_NOT_FOUND)
                    {
                        visible_paint = false;
                        r = FVM_OK;
                    }
                    else if (r != FVM_OK)
                    {
                        return r;
                    }
                    else
                    {
                        paint_map = &map;
                    }
                }
                if (!visible_paint)
                {
                    /* EN: A collapsed plane has no fill, but may have an affine stroke.
                     * RU: Вырожденная плоскость без заливки может иметь affine-обводку. */
                }
                else if (mesh_paint && (!projection || textured_mesh) && !sink)
                {
                    FVM_GraphicsMesh *mesh = 0;
                    r = projection ? fvm_movieclip_mesh_project_device(c, part, projection->world,
                        projection->camera, projection->device, projection->viewport, &mesh) :
                        fvm_movieclip_mesh_device(c, part, world, &mesh);
                    if (r == FVM_OK)
                    {
                        const FVM_RasterColor solid = color(rgb, a, transform);
                        r = textured ? fvm_movieclip_bitmap_draw_mesh(c, part, mesh, surface,
                                transform.multiply, transform.add, recording) :
                            recording ? fvm_movie_raster_mesh(recording, mesh, solid, 0,
                                FVM_GRAPHICS_MESH_MAX_RASTER_WORK) :
                            fvm_graphics_mesh_draw(mesh, surface, solid, 0, FVM_GRAPHICS_MESH_MAX_RASTER_WORK);
                    }
                    fvm_graphics_mesh_destroy(mesh);
                }
                else if (textured)
                {
                    r = fvm_movieclip_bitmap_draw(
                        c, part, paint_map ? identity() : world, fill_path, surface,
                        transform.multiply, transform.add, even_odd, 0, FVM_STROKE_CAP_ROUND,
                        FVM_STROKE_JOIN_ROUND, recording, FVM_STROKE_MITER_DEFAULT_LIMIT, paint_map);
                }
                else if (part->properties.find("gradient") != part->properties.end())
                {
                    r = fvm_movieclip_gradient_draw(
                        c, part, paint_map ? identity() : world, fill_path, surface,
                        transform.multiply, transform.add, even_odd, 0, FVM_STROKE_CAP_ROUND,
                        FVM_STROKE_JOIN_ROUND, recording, FVM_STROKE_MITER_DEFAULT_LIMIT, paint_map);
                }
                else
                {
                    r = sink ? sink(sink_data, fill_path, color(rgb, a, transform), 0, even_odd)
                             : recording ? fvm_movie_raster_path(recording, fill_path, color(rgb, a, transform),
                                 0, even_odd, c->stage_quality != FVM_STAGE_QUALITY_LOW)
                             : fvm_path_draw_quality(fill_path,
                                                     surface,
                                                     color(rgb, a, transform),
                                                     0,
                                                     even_odd,
                                                     c->stage_quality != FVM_STAGE_QUALITY_LOW);
                }
                if (r == FVM_OK && coverage && visible_paint)
                {
                    FVM_RasterColor opaque = {255, 255, 255, 255};
                    r = fvm_path_draw_quality(
                        fill_path, coverage, opaque, 0, even_odd, c->stage_quality != FVM_STAGE_QUALITY_LOW);
                }
            }
        }
        if (r == FVM_OK && stroke)
        {
            FVM_StrokeCaps cap;
            unsigned join = FVM_STROKE_JOIN_ROUND;
            double miter_limit = FVM_STROKE_MITER_DEFAULT_LIMIT;
            unsigned scale_mode = FVM_STROKE_SCALE_NORMAL;
            unsigned pixel_hinting = 0;
            r = stroke_selectors(part, cap, join, miter_limit, scale_mode, pixel_hinting);
            if (r != FVM_OK)
            {
                return r;
            }
            r = numeric(c, part, "lineRgb", rgb);
            if (r == FVM_OK)
            {
                r = numeric(c, part, "lineAlpha", a);
            }
            if (r == FVM_OK)
            {
                r = numeric(c, part, "width", width);
            }
            if (r == FVM_OK && width < 0)
            {
                return FVM_INVALID_ARGUMENT;
            }
            const bool screen_space = width == 0 || scale_mode == FVM_STROKE_SCALE_NONE;
            if (r == FVM_OK && projection && !pixel_hinting &&
                (screen_space || scale_mode == FVM_STROKE_SCALE_NORMAL))
            {
                r = render_projective_stroke(c, part, p, *projection, width == 0 ? 1 : width, screen_space, cap, join,
                    miter_limit, rgb, a, transform, surface, coverage, sink, sink_data, recording);
                if (r != FVM_OK)
                {
                    return r;
                }
                continue;
            }
            if (r == FVM_OK && spatial_fill)
            {
                /* EN: Only unresolved axis-dependent/hinted strokes retain the affine path.
                 * RU: Только неподдержанные одноосевые/подсказанные обводки сохраняют affine-путь. */
                r = fvm_path_transform(p, &world);
            }
            double effective = r == FVM_OK ? stroke_width(width, world, scale_mode) : 0;
            if (pixel_hinting && effective > 0)
            {
                r = hint_stroke(p, effective);
            }
            if (r == FVM_OK && effective > 0)
            {
                if (part->properties.find("lineBitmap") != part->properties.end())
                {
                    r = fvm_movieclip_bitmap_draw(c,
                                                  part,
                                                  world,
                                                  p,
                                                  surface,
                                                  transform.multiply,
                                                  transform.add,
                                                  0,
                                                  effective,
                                                  cap,
                                                  join, recording, miter_limit);
                }
                else if (part->properties.find("lineGradient") != part->properties.end())
                {
                    r = fvm_movieclip_gradient_draw(c,
                                                    part,
                                                    world,
                                                    p,
                                                    surface,
                                                    transform.multiply,
                                                    transform.add,
                                                    0,
                                                    effective,
                                                    cap,
                                                    join, recording, miter_limit);
                }
                else
                {
                    if (sink && (cap.start != FVM_STROKE_CAP_ROUND || cap.end != FVM_STROKE_CAP_ROUND ||
                        join != FVM_STROKE_JOIN_ROUND))
                    {
                        return FVM_UNSUPPORTED;
                    }
                    r = sink ? sink(sink_data, p, color(rgb, a, transform), effective, 0)
                             : recording ? fvm_movie_raster_path(recording, p, color(rgb, a, transform),
                                 effective, 0, c->stage_quality != FVM_STAGE_QUALITY_LOW,
                                 cap, join, miter_limit)
                             : fvm_path_draw_quality(p,
                                                     surface,
                                                     color(rgb, a, transform),
                                                     effective,
                                                     0,
                                                     c->stage_quality != FVM_STAGE_QUALITY_LOW,
                                                     cap,
                                                     join,
                                                     miter_limit);
                }
            }
            if (r == FVM_OK && coverage && effective > 0)
            {
                FVM_RasterColor opaque = {255, 255, 255, 255};
                r = fvm_path_draw_quality(p,
                                          coverage,
                                          opaque,
                                          effective,
                                          0,
                                          c->stage_quality != FVM_STAGE_QUALITY_LOW,
                                          cap,
                                          join,
                                          miter_limit);
            }
        }
        if (r != FVM_OK)
        {
            return r;
        }
    }
    return r;
}
