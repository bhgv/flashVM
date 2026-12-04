/* Copyright (c) 2026 bhgv
 * EN: Connect Scale9 to the existing MovieClip bounds, projection and painter.
 * RU: Подключение Scale9 к габаритам, проекции и отрисовке MovieClip.
 */


/* [GC:] EN: Read an instance's override or the authored center rectangle.
 * RU: Прочитать сетку экземпляра либо центральный прямоугольник из словаря. */
FVM_Result scale_grid_rect(FVM_Context *context, FVM_Object *clip, FVM_Object *data,
    FVM_PathBounds &center, bool &present)
{
    present = false;
    const Properties::const_iterator override = data->properties.find("scale_grid_override");
    const Properties::const_iterator legacy = clip->properties.find("scale9Grid");
    if (override != data->properties.end() || legacy != clip->properties.end())
    {
        const FVM_Value &value = override != data->properties.end() ? override->second : legacy->second;
        if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
        {
            return FVM_OK;
        }
        if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != context)
        {
            return FVM_OK;
        }
        unsigned version = 0;
        FVM_Result result = fvm_movieclip_movie_version(context, clip, &version);
        if (result != FVM_OK || (version && version < FVM_SWF_VERSION_8))
        {
            return result;
        }
        FVM_Object *rectangle = value.object;
        double width = 0;
        double height = 0;
        result = numeric(context, rectangle, "x", center.x_min);
        if (result == FVM_OK)
        {
            result = numeric(context, rectangle, "y", center.y_min);
        }
        if (result == FVM_OK)
        {
            result = numeric(context, rectangle, "width", width);
        }
        if (result == FVM_OK)
        {
            result = numeric(context, rectangle, "height", height);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        center.x_max = center.x_min + width;
        center.y_max = center.y_min + height;
        present = true;
        return FVM_OK;
    }
    FVM_Object *definition = 0;
    FVM_Object *grid = 0;
    if (private_object(data, "scene_symbol", definition) != FVM_OK ||
        private_object(definition, "scaling_grid", grid) != FVM_OK)
    {
        return FVM_OK;
    }
    if (!grid || grid->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const char *names[] = {"xMin", "yMin", "xMax", "yMax"};
    double *coordinates[] = {&center.x_min, &center.y_min, &center.x_max, &center.y_max};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        FVM_Value value;
        const FVM_Result result = field(grid, names[i], value);
        if (result != FVM_OK || value.type != FVM_VALUE_NUMBER || !(std::fabs(value.number) <= DBL_MAX))
        {
            return FVM_INVALID_ARGUMENT;
        }
        *coordinates[i] = value.number;
    }
    present = true;
    return FVM_OK;
}


/* [GC:] EN: Read clip's center rectangle into a detached flash.geom.Rectangle,
 * or return null if no grid is active. The native call retains clip.
 * RU: Вернуть центр сетки clip отдельным flash.geom.Rectangle или null.
 * Нативный вызов удерживает клип. */
FVM_Result scale_grid_get(FVM_Context *context, FVM_Object *clip, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = 0;
    FVM_Result result = state(clip, data);
    FVM_PathBounds center;
    bool present = false;
    if (result == FVM_OK)
    {
        result = scale_grid_rect(context, clip, data, center, present);
    }
    if (result != FVM_OK || !present)
    {
        *out = object(0);
        return result;
    }
    const double coordinates[] = {center.x_min, center.y_min, center.x_max - center.x_min, center.y_max - center.y_min};
    FVM_Value args[4];
    for (size_t i = 0; i < sizeof(args) / sizeof(args[0]); ++i)
    {
        args[i] = number(coordinates[i]);
    }
    FVM_Object *rectangle = 0;
    result = fvm_construct(context, "flash.geom.Rectangle", 4, args, &rectangle);
    if (result == FVM_OK)
    {
        *out = object(rectangle);
    }
    return result;
}


/* [GC:] EN: Copy the four coordinates in args into clip's private grid. Null
 * disables the grid even if the source symbol declared one.
 * RU: Скопировать четыре координаты из args в состояние clip. Null отключает
 * и сетку, заданную символом SWF. */
FVM_Result scale_grid_set(FVM_Context *context, FVM_Object *clip, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *)
{
    FVM_Object *data = 0;
    if (count != 1 || state(clip, data) != FVM_OK ||
        (args->type != FVM_VALUE_NULL && args->type != FVM_VALUE_UNDEFINED &&
         (args->type != FVM_VALUE_OBJECT || !args->object || args->object->owner != context)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *rectangle = 0;
    if (args->type == FVM_VALUE_OBJECT)
    {
        const char *names[] = {"x", "y", "width", "height"};
        double coordinates[4];
        for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            const FVM_Result result = numeric(context, args->object, names[i], coordinates[i]);
            if (result != FVM_OK || !(std::fabs(coordinates[i]) <= DBL_MAX))
            {
                return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
            }
        }
        FVM_Result result = fvm_object_create(context, &rectangle);
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            rectangle->properties[names[i]] = number(coordinates[i]);
        }
    }
    data->properties["scale_grid_override"] = object(rectangle);
    fvm_value_undefined(out);
    context->stage_update_pending = true;
    return FVM_OK;
}


/* [GC:] EN: Derive the natural bounds from the current graphics and the frame's children.
 * RU: Получить исходные габариты из текущей графики и дочерних фигур кадра. */
FVM_Result prepare_scale_grid(FVM_Context *context, FVM_Object *clip, FVM_Object *data,
    const FVM_Affine &projected, FVM_MovieScaleGrid &grid, bool &active)
{
    FVM_PathBounds center;
    bool present = false;
    active = false;
    FVM_Result result = scale_grid_rect(context, clip, data, center, present);
    if (result != FVM_OK || !present)
    {
        return result;
    }
    FVM_Affine own;
    result = local_matrix(context, clip, own);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_PathBounds natural;
    bool any = false;
    result = bounds(context, clip, identity(), true, natural, any, 0, true, false);
    if (result == FVM_OK && any)
    {
        active = fvm_movie_scale_grid(natural, center, own, projected, grid);
    }
    return result;
}


/* [GC:] EN: Paint one scaled clip as cropped slices while keeping its outer effects together.
 * RU: Нарисовать масштабированный клип по участкам с общей внешней группой эффектов. */
FVM_Result render_scale_grid(FVM_Context *context, FVM_Object *clip, FVM_Object *data, FVM_RasterSurface *surface,
    const ColorAffine &parent_color, unsigned depth, const FVM_Affine *drawing_base, FVM_RasterSurface *coverage,
    FVM_MoviePathSink sink, FVM_MovieRaster *recording, const FVM_Affine &world, const FVM_Affine &projected,
    const FVM_Affine *viewport, bool silhouette, bool &handled)
{
    handled = false;
    if (drawing_base && !depth)
    {
        return FVM_OK;
    }
    FVM_MovieScaleGrid grid;
    FVM_Result result = prepare_scale_grid(context, clip, data, projected, grid, handled);
    if (result != FVM_OK || !handled)
    {
        return result;
    }
    if (coverage || sink)
    {
        return FVM_UNSUPPORTED;
    }

    FVM_Affine inverse = world;
    if (!invert(inverse))
    {
        return FVM_OK;
    }
    MaskRecording temporary;
    if (!recording)
    {
        const FVM_RasterColor transparent = {0, 0, 0, 0};
        temporary.job = fvm_movie_raster_create(surface->width, surface->height, transparent);
        recording = temporary.job;
        if (!recording)
        {
            return FVM_OUT_OF_MEMORY;
        }
    }
    FVM_MovieEffectLayer effects;
    result = silhouette ? FVM_OK : effects.begin(data, surface, false, recording, viewport);
    for (unsigned row = 0; result == FVM_OK && row + 1 < FVM_SCALE_GRID_LINES; ++row)
    {
        for (unsigned column = 0; result == FVM_OK && column + 1 < FVM_SCALE_GRID_LINES; ++column)
        {
            FVM_MovieRaster *slice = 0;
            FVM_Affine projection;
            result = fvm_movie_scale_slice(recording, grid, column, row, projection, &slice);
            if (result == FVM_OK && slice)
            {
                const FVM_Affine correction = multiply(projection, inverse);
                if (drawing_base)
                {
                    const FVM_Affine base = multiply(correction, *drawing_base);
                    result = render(context, clip, surface, parent_color, depth, &base, 0, 0, 0, 0, slice, true,
                        true, silhouette);
                }
                else
                {
                    result = render(context, clip, surface, parent_color, depth, 0, 0, &correction, 0, 0, slice,
                        true, true, silhouette);
                }
            }
        }
    }
    if (result == FVM_OK)
    {
        result = effects.finish(surface);
    }
    return result == FVM_OK && temporary.job ? fvm_movie_raster_composite(temporary.job, surface) : result;
}
