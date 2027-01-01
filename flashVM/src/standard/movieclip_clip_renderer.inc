/* Copyright (c) 2027 bhgv
 * EN: Render clips and their descendants in display order.
 * RU: Отрисовывать клипы и потомков в порядке показа.
 */


/* Render the current value. */
FVM_Result render_clip(FVM_Context *c,
                  FVM_Object *o,
                  FVM_RasterSurface *surface,
                  const ColorAffine &parent_color,
                  unsigned int depth,
                  const FVM_Affine *drawing_base,
                  FVM_RasterSurface *coverage,
                  const FVM_Affine *viewport,
                  FVM_MoviePathSink sink,
                  void *sink_data, FVM_MovieRaster *recording, bool inside_grid, bool inside_mask, bool silhouette,
                  const SpatialDrawingBasis *basis)
{
    if (!o || o->owner != c || depth > FVM_MOVIECLIP_RENDER_MAX_DEPTH)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_Object *data = 0, *paths = 0, *children = 0;
    FVM_Result r = state(o, data);
    if (r != FVM_OK || !data || data->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!inside_mask)
    {
        FVM_Object *masked = 0;
        r = fvm_movieclip_mask_link(c, o, true, masked, basis ? basis->root : 0);
        if (r != FVM_OK || masked)
        {
            return r;
        }
    }
    if ((!drawing_base || depth) && !inside_mask)
    {
        double visible = 0;
        r = numeric(c, o, "_visible", visible);
        if (r != FVM_OK)
        {
            return r;
        }
        if (!visible)
        {
            return FVM_OK;
        }
    }
    ColorAffine transform = parent_color;
    if ((!drawing_base || depth) && !silhouette)
    {
        r = display_color(c, o, data, parent_color, transform);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    double scroll[4];
    const bool cropped = fvm_movieclip_viewport::rectangle(*data, scroll);
    if (cropped && !(scroll[2] > 0 && scroll[3] > 0))
    {
        return FVM_OK;
    }
    FVM_Affine world;
    if (drawing_base)
    {
        world = *drawing_base;
        if (depth)
        {
            FVM_Affine local;
            r = visual_matrix(c, o, local);
            if (r != FVM_OK)
            {
                return r;
            }
            world = multiply(world, local);
        }
        else if (cropped)
        {
            offset_viewport(world, scroll[0], scroll[1]);
        }
    }
    else
    {
        r = matrix(c, o, world);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    const FVM_Affine unprojected = world;
    /* Host viewport is applied after the script world matrix, once per node.
     * Normal child recursion recomputes authored world matrices, not this projected copy. */
    if (viewport)
    {
        world = multiply(*viewport, world);
    }
    if (!drawing_base || depth)
    {
        r = bitmap_snap(data, world);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (!inside_mask && !silhouette)
    {
        bool handled = false;
        r = render_script_mask(c, o, surface, parent_color, depth, drawing_base, viewport, world, coverage,
            sink, recording, handled, basis);
        if (r != FVM_OK || handled)
        {
            fvm_preview_layers_discard(c->preview_layers);
            return r;
        }
    }
    SpatialRender spatial;
    bool projected = false;
    if ((!drawing_base || basis) && !inside_grid)
    {
        r = spatial_render_state(c, o, surface, viewport, recording, spatial, projected, basis);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    const SpatialRender *projection = projected ? &spatial : 0;
    /* EN: No affine Scale9 deformation of projected fill geometry.
     * RU: Не деформировать перспективную заливку affine Scale9. */
    if (!inside_grid && !projection)
    {
        bool handled = false;
        r = render_scale_grid(c, o, data, surface, parent_color, depth, drawing_base, coverage, sink,
            recording, unprojected, world, viewport, silhouette, handled);
        if (r != FVM_OK || handled)
        {
            fvm_preview_layers_discard(c->preview_layers);
            return r;
        }
    }
    const bool reusable = !drawing_base && !inside_mask && !inside_grid && !silhouette && !projection && !coverage && !sink;
    const DesktopCaptureTag tag = desktop_capture_tag(c, o, drawing_base ? 0 : recording, transform, reusable);
    if (tag.stamp.identity &&
        fvm_movie_raster_retain_pane(recording, tag.key, world, tag.width, tag.height, tag.header, tag.stamp))
    {
        return FVM_OK;
    }
    FVM_OpaqueCropStamp crop_stamp = {};
    FVM_RasterCache *crop_cache = reusable && cropped && !tag.key ?
        source_gutter_cache(*c, *o, *data, recording, world, transform, scroll, crop_stamp) : 0;
    if (crop_cache && fvm_movie_raster_retain_crop(recording, crop_cache, crop_stamp))
    {
        return FVM_OK;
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
    if (!paths || paths->owner != c || !children || children->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_MovieRaster *parent_recording = recording;
    const size_t first_paint = fvm_movie_raster_count(parent_recording);
    MaskRecording temporary;
    if (cropped)
    {
        if (coverage || sink)
        {
            return FVM_UNSUPPORTED;
        }
        const FVM_PathBounds box = {scroll[0], scroll[1], scroll[0] + scroll[2], scroll[1] + scroll[3]};
        r = viewport_group(surface, box, world, temporary, recording, projection);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    FVM_MovieEffectLayer effects;
    /* EN: AVM1 and AVM2 share the exact dragged identity, regardless of depth.
     * RU: AVM1 и AVM2 используют ту же цель перетаскивания на любой глубине. */
    const bool drag = c->drag_clip == o && !drawing_base && !inside_mask;
    r = inside_grid || silhouette ? FVM_OK :
        effects.begin(data, surface, coverage != 0 || sink != 0, recording, viewport, drag);
    if (r != FVM_OK)
    {
        return r;
    }
    const bool track_debug = recording && recording == parent_recording &&
        fvm_movie_raster_captures_clips(recording);
    if (cropped || (recording && !track_debug) || coverage || sink || drag || projection || !viewport)
    {
        fvm_preview_layers_discard(c->preview_layers);
    }
    if (!silhouette)
    {
        r = viewport_background(c, o, data, surface, coverage, sink, sink_data, recording, world, transform, projection);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    if (!silhouette && !coverage && !sink)
    {
        r = render_snapshot_selection(c, *data, world, transform, surface, recording);
        if (r != FVM_OK)
        {
            return r;
        }
    }
    FVM_Object *published = display_value(o);
    if (published != o)
    {
        fvm_preview_layers_discard(c->preview_layers);
        if (silhouette)
        {
            return FVM_OK;
        }
        if (sink)
        {
            return FVM_UNSUPPORTED;
        }
        r = render_text(c, published, world, transform, depth, surface, coverage, recording);
        return finish_viewport(c, temporary, surface, r == FVM_OK ? effects.finish(c, surface) : r);
    }
    r = FVM_UNSUPPORTED;
    if (!projection && c->preview_layers && viewport && !drawing_base && !inside_mask && !inside_grid &&
        (!recording || track_debug) && !coverage && !sink && !silhouette)
    {
        r = render_preview_vector(c, o, paths, world, transform, surface);
    }
    if (r == FVM_UNSUPPORTED || track_debug)
    {
        if (r != FVM_OK && !paths->indexed.empty())
        {
            fvm_preview_layers_discard(c->preview_layers);
        }
        r = render_vector_paints(c, paths, world, transform, surface, coverage, sink, sink_data, recording, silhouette, projection);
    }
    if (r != FVM_OK)
    {
        return r;
    }
    /* [GC:] Child identities are captured after this node's drawing getters. */
    const FVM_Affine &child_base = viewport ? unprojected : world;
    r = render_children(c, o, data, children, surface, transform, depth, drawing_base ? &child_base : 0,
        coverage, viewport, sink, sink_data, recording, silhouette, basis);
    if (r != FVM_OK)
    {
        return r;
    }
    if (tag.key)
    {
        fvm_movie_raster_mark_pane(parent_recording, tag.key, first_paint, world,
            tag.width, tag.height, tag.header, tag.stamp);
    }
    if (crop_cache)
    {
        fvm_movie_raster_cache_crop(parent_recording, first_paint, crop_cache, crop_stamp);
    }
    return finish_viewport(c, temporary, surface, effects.finish(c, surface));
}


/* EN: Render an AVM1 clip in its normal painter order and optionally mark
 * the completed subtree on the detached debugger recording.
 * RU: Отрисовать клип в штатном порядке и сохранить диапазон поддерева
 * при записи независимого кадра отладки. */
FVM_Result render(FVM_Context *c, FVM_Object *o, FVM_RasterSurface *surface, const ColorAffine &parent_color,
    unsigned int depth, const FVM_Affine *drawing_base, FVM_RasterSurface *coverage, const FVM_Affine *viewport,
    FVM_MoviePathSink sink, void *sink_data, FVM_MovieRaster *recording, bool inside_grid, bool inside_mask, bool silhouette,
    const SpatialDrawingBasis *basis)
{
    const unsigned long id = !silhouette && fvm_movie_raster_captures_clips(recording) ? fvm_debug_clip_id(c, o) : 0;
    const size_t first = id ? fvm_movie_raster_count(recording) : 0;
    /* EN: Share sample work across all synchronous sublayers of this render.
     * RU: Общий учёт отсчётов всех синхронных дочерних слоёв отрисовки. */
    FVM_ExecutionWorkScope work(c, surface && !recording);
    const FVM_Result result = render_clip(c, o, surface, parent_color, depth, drawing_base, coverage, viewport,
        sink, sink_data, recording, inside_grid, inside_mask, silhouette, basis);
    return result == FVM_OK && id ? fvm_movie_raster_clip_span(recording, id, first) : result;
}


#include "movieclip_actions.inc"
