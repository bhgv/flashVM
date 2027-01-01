/* Copyright (c) 2027 bhgv
 * EN: Render a view and capture retained scene data for raster workers.
 * RU: Отрисовывать вид и сохранять данные сцены для рабочих потоков растеризации.
 */


/* Render movieclip. */
/* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
extern "C" FVM_Result fvm_movieclip_render(
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_Context *c,
    FVM_Object *o,
    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
    FVM_RasterSurface *surface)
/* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
{ /* [GC:] Выбираем безопасную ветку обработки состояния сборки или корней. */
    if (!c || !o || o->owner != c || !surface)
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    try
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    {


        /* [GC:] Защищаем время выполнения нативного обработчика от повторного входа в сборщик. */
        FVM_NativeCallGuard guard(c);
        /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        FVM_Object *scene = fvm_avm2::presented_scene(c, o);
        ColorAffine root_color;
        FVM_Result r = ancestor_color(c, scene, root_color);
        if (r == FVM_OK)
        {
            r = render(c, scene, surface, root_color, 0);
        }
        return r == FVM_OK ? fvm_redraw_outline(*c, o, *surface) : r;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Сохраняем корректное состояние сборщика при исключениях. */
    catch (const std::bad_alloc &)
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    { /* [GC:] Возвращаем результат операции сборщика или защиты корней. */
        return FVM_OUT_OF_MEMORY;
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
    }
    /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
}


/* Present through a host view while retaining ordinary root visibility, pose and color.
 * [GC:] Copy host matrix before rendering getters; no script-visible transform is modified. */
extern "C" FVM_Result
fvm_movieclip_render_view(FVM_Context *c, FVM_Object *clip, FVM_RasterSurface *surface, const FVM_Affine *view)
{
    if (!c || !clip || clip->owner != c || !surface || !view || c->destroying || c->gc_collecting || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const double values[FVM_MOVIECLIP_VIEW_COMPONENTS] = {view->xx, view->yx, view->xy, view->yy, view->x0, view->y0};
    for (unsigned int i = 0; i < FVM_MOVIECLIP_VIEW_COMPONENTS; ++i)
    {
        if (values[i] != values[i] || values[i] > DBL_MAX || values[i] < -DBL_MAX)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    FVM_Affine viewport = *view;
    try
    {


        FVM_NativeCallGuard guard(c);
        fvm_detail::vector<FVM_Object *> roots;
        fvm_movieclip_levels::snapshot(c, clip, roots);
        FVM_Result result = FVM_OK;
        for (size_t i = 0; i <= roots.size() && result == FVM_OK; ++i)
        {
            FVM_Object *layer = i ? roots[i - 1] : fvm_avm2::presented_scene(c, clip);
            ColorAffine root_color;
            result = ancestor_color(c, layer, root_color);
            if (result == FVM_OK)
            {
                result = render(c, layer, surface, root_color, 0, 0, 0, &viewport);
            }
        }
        return result == FVM_OK ? fvm_redraw_outline(*c, clip, *surface) : result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


#include "movieclip_host_layers_entry.inc"


/* [GC:] EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movieclip_stamp_source_gutter(FVM_Context *context, FVM_Object *clip, unsigned long revision)
{
    FVM_Object *data = 0;
    if (!clip || clip->owner != context || state(clip, data) != FVM_OK || !data || data->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value stamp;
    fvm_value_number(&stamp, (double)revision);
    return fvm_object_set(context, data, "sourceGutterRevision", &stamp);
}

/* EN: Capture the provided viewport. Debug recording includes the other SWF
 * levels and copies paint ranges for individual clips.
 * RU: Записать указанную область. Отладочная запись включает уровни SWF
 * и сохраняет диапазоны отдельных клипов. */
static FVM_Result capture_raster(FVM_Context *c, FVM_Object *clip, const FVM_Affine *view,
    unsigned width, unsigned height, FVM_RasterColor background, FVM_MovieRaster **out, bool debug, bool focused = false,
    const FVM_DesktopCapture *reuse = 0)
{
    if (!c || !clip || clip->owner != c || !view || !out || !width || !height ||
        width > 4096 || height > 4096 || c->destroying || c->gc_collecting || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_MovieRaster *recording = fvm_movie_raster_create(width, height, background);
    if (!recording)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_movie_raster_capture_policy(recording, reuse);
    FVM_Result result = FVM_OK;
    try
    {
        FVM_NativeCallGuard guard(c);
        FVM_RasterSurface extent = {0, width, height, (size_t)width * 4};
        fvm_detail::vector<FVM_Object *> levels;
        if (debug)
        {
            fvm_movie_raster_enable_debug(recording);
            if (!focused)
            {
                fvm_movieclip_levels::snapshot(c, clip, levels);
            }
        }
        for (size_t i = 0; i <= levels.size() && result == FVM_OK; ++i)
        {
            FVM_Object *layer = i ? levels[i - 1] : focused ? clip : fvm_avm2::presented_scene(c, clip);
            ColorAffine root_color;
            if (focused)
            {
                const FVM_Affine base = identity();
                /* Depth one preserves the selected clip's own transform, color and visibility. */
                result = render(c, layer, &extent, root_color, 1, &base, 0, view, 0, 0, recording);
            }
            else
            {
                result = ancestor_color(c, layer, root_color);
                if (result == FVM_OK)
                {
                    result = render(c, layer, &extent, root_color, 0, 0, 0, view, 0, 0, recording);
                }
            }
        }
        if (result == FVM_OK && !focused)
        {
            result = fvm_redraw_outline(*c, clip, extent, recording);
        }
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    if (result != FVM_OK)
    {
        fvm_movie_raster_destroy(recording);
        return result;
    }
    fvm_movie_raster_capture_policy(recording, 0);
    if (reuse)
    {
        if (!c->raster_cache)
        {
            c->raster_cache = fvm_raster_cache_create(c->runtime->config.memory_limit_bytes);
        }
        fvm_movie_raster_pane_cache(recording, c->raster_cache);
    }
    *out = recording;
    return FVM_OK;
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_capture(FVM_Context *c, FVM_Object *clip, const FVM_Affine *view,
    unsigned width, unsigned height, FVM_RasterColor background, FVM_MovieRaster **out)
{
    return capture_raster(c, clip, view, width, height, background, out, false);
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_capture_desktop(FVM_Context *c, FVM_Object *clip, const FVM_Affine *view,
    unsigned width, unsigned height, FVM_RasterColor background, const FVM_DesktopCapture *reuse,
    FVM_MovieRaster **out)
{
    if (!reuse || (reuse->dirty_count && !reuse->dirty_keys) || (reuse->clean_count && !reuse->clean_keys))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_Result result = capture_raster(c, clip, view, width, height, background, out, false, false, reuse);
    if (result != FVM_OK || (fvm_movie_raster_retained_compatible(*out) &&
        !(reuse->model && reuse->model->cut && fvm_movie_raster_reused_panes(*out))))
    {
        return result;
    }
    fvm_movie_raster_destroy(*out);
    *out = 0;
    if (reuse->model)
    {
        reuse->model->cut = 0;
    }
    const FVM_DesktopCapture fresh = {0, 0, 0, 0, 0, reuse->model};
    return capture_raster(c, clip, view, width, height, background, out, false, false, &fresh);
}


/* EN/RU: See movie_raster_debug.hpp. / См. movie_raster_debug.hpp. */
FVM_Result fvm_movie_raster_capture_debug(FVM_Context *c, FVM_Object *clip, const FVM_Affine *view,
    unsigned width, unsigned height, FVM_RasterColor background, FVM_MovieRaster **out)
{
    return capture_raster(c, clip, view, width, height, background, out, true);
}


#include "movieclip_debug_focus.inc"


/* Capture native solid contours through the same protected traversal as rendering.
 * All callback state is call-local, so nested captures cannot redirect another job. */
extern "C" FVM_Result fvm_movieclip_capture_paths(
    FVM_Context *c, FVM_Object *clip, const FVM_Affine *view, FVM_MoviePathSink sink, void *userdata)
{
    if (!c || !clip || clip->owner != c || !view || !sink || c->destroying || c->gc_collecting || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (c->stage_quality == FVM_STAGE_QUALITY_LOW)
    {
        return FVM_UNSUPPORTED;
    }
    const double values[FVM_MOVIECLIP_VIEW_COMPONENTS] = {view->xx, view->yx, view->xy, view->yy, view->x0, view->y0};
    for (unsigned int i = 0; i < FVM_MOVIECLIP_VIEW_COMPONENTS; ++i)
    {
        if (values[i] != values[i] || values[i] > DBL_MAX || values[i] < -DBL_MAX)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    const FVM_Affine viewport = *view;
    try
    {


        FVM_NativeCallGuard guard(c);
        ColorAffine root_color;
        FVM_Result result = ancestor_color(c, clip, root_color);
        return result == FVM_OK ? render(c, clip, 0, root_color, 0, 0, 0, &viewport, sink, userdata) : result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* [GC:] EN: Render retained source clip in context c to surface with matrix,
 * four color multipliers/offsets and optional coverage. Ignore source pose/color;
 * spatial_children selects AVM2 drawing-root projection. Owner thread; errors
 * propagate to the caller's scratch transaction; no ownership transfer.
 * RU: Нарисовать удерживаемый clip контекста c в surface с matrix, четырьмя
 * множителями/смещениями цвета и необязательным coverage. Игнорировать позу/цвет
 * корня; spatial_children включает проекцию AVM2. Поток-владелец; ошибки
 * передаются транзакции scratch-буфера; владение не передаётся. */
FVM_Result fvm_movieclip_render_bitmap(FVM_Context *c,
                                       FVM_Object *clip,
                                       FVM_RasterSurface *surface,
                                       const FVM_Affine &matrix,
                                       const double *multipliers,
                                       const double *offsets,
                                       FVM_RasterSurface *coverage, bool spatial_children)
{
    if (!c || !clip || clip->owner != c || !surface || !multipliers || !offsets)
    {
        return FVM_INVALID_ARGUMENT;
    }


    /* [GC:] The caller retains source and destination while script getters inspect child poses. */
    FVM_NativeCallGuard guard(c);
    ColorAffine color;
    for (unsigned i = 0; i < 4; ++i)
    {
        color.multiply[i] = multipliers[i];
        color.add[i] = offsets[i];
    }
    const SpatialDrawingBasis basis = {clip, matrix};
    return render(c, clip, surface, color, 0, &matrix, coverage, 0, 0, 0, 0,
        false, false, false, spatial_children ? &basis : 0);
}
