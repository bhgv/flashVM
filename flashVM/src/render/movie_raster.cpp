/* Copyright (c) 2026 bhgv
 * EN: Record and replay detached FlashVM paths, glyph contours and bitmap paints.
 * RU: Запись и растеризация независимых контуров FlashVM, текста и изображений.
 */
#include "movie_raster.hpp"
#include "movie_raster_debug.hpp"
#include "movie_raster_tile.hpp"
#include "movie_raster_cache.hpp"
#include "display_filter_pixels.hpp"
#include "raster_blit.h"
#include "../../ports/monotonic_port.h"
#ifdef RENDER_JOBS
#include "flashvm/render_jobs.h"
#endif
#include "../capi/graphics_mesh_internal.hpp"
#include "../capi/projective_paint_internal.hpp"
#include "../details/vector.hpp"
#include <climits>
#include <cstring>
#include <cmath>
#include <new>
#include <vector>

namespace
{
const size_t max_recording_bytes = 96U * 1024U * 1024U; /* Bounds copied paints per frame. */
enum PaintKind { Solid, Bitmap, Gradient, Text, Group, Mesh, FrozenPane };

/* EN: Own the exact stamp and optional frozen pixels of one opaque crop.
 * RU: Владеть точной меткой и готовыми пикселями непрозрачной области. */
struct RetainedCrop
{
    FVM_RasterCache *cache;                /* Shared context raster cache. */
    fvm_detail::vector<unsigned char> key; /* Clip identity and validated raster inputs. */
    int x, y;                             /* Integer destination in recording coordinates. */
    unsigned width, height;               /* Complete cropped extent. */

    /* EN: Prepare an unbound crop. / RU: Подготовить незакреплённую область. */
    RetainedCrop() : cache(0), x(0), y(0), width(0), height(0) {}

    /* EN: Release the recording reference. / RU: Освободить ссылку записи. */
    ~RetainedCrop() { fvm_raster_cache_release(cache); }
};

/* EN: Retain a clipped run while borrowing silhouettes from the parent recording.
 * RU: Владеть группой рисования, заимствуя маски из родительской записи. */
struct PaintGroup
{
    FVM_MovieRaster *content;                      /* Owned recording of masked child paints. */
    fvm_detail::vector<FVM_MovieRaster *> masks;    /* Immutable silhouettes owned by the parent. */
    fvm_detail::vector<FVM_DisplayFilter> filters;   /* Copied effects in SWF order. */
    unsigned blend;                               /* Composition into the owning destination. */
    bool cropped;                                /* Restrict scratch and replay to the given view bounds. */
    FVM_PathBounds crop;                          /* Device-space extent of the clipping polygon. */
    FVM_RasterCache *cache;                       /* Optional retained native plane cache. */
    bool cache_only;                              /* Preserve direct replay if no caching is possible. */


    /* EN: Initialize ownership before adding a run. / RU: Подготовить владение до добавления группы. */
    PaintGroup() : content(0), blend(FVM_BLEND_NORMAL), cropped(false), crop(), cache(0), cache_only(false)
    {
    }


    /* EN: Release content while silhouettes are still alive. / RU: Освободить группу, пока маски живы. */
    ~PaintGroup()
    {
        fvm_movie_raster_destroy(content);
        fvm_raster_cache_release(cache);
    }
};

struct Paint
{
    PaintKind kind;
    FVM_Path *path;
    FVM_GraphicsMesh *mesh; /* Owned device-space triangles for Mesh only. */
    unsigned long mesh_work; /* Per-replay candidate-pixel limit. */
    bool mesh_textured; /* Mesh uses the copied bitmap style when true. */
    PaintGroup *group; /* Own a clipped run for Group commands only. */
    FVM_DeferredRaster *deferred;
    RasterPlane *frozen; /* Shared immutable pixels, for FrozenPane only. */
    RetainedCrop *opaque_crop; /* Certified clipped widget, with vectors only on a miss. */
    int frozen_x, frozen_y; /* Pane origin in this snapshot's device coordinates. */
    FVM_RasterColor color;
    FVM_Affine matrix;
    FVM_TextFieldScrollInfo viewport;
    FVM_RasterCache *row_cache;           /* Shared native coverage cache, Text only. */
    FVM_RasterCache *halo_cache;          /* Optional background coverage source, Text only. */
    fvm_detail::vector<size_t> row_ends; /* Exclusive command end of each distinct Text row. */
    bool projective; /* EN: Inverse homography for bitmap/gradient fills. / RU: Обратная гомография заливок. */
    FVM_ProjectivePaintMap projection;
    FVM_BitmapPaint bitmap;
    FVM_RasterSurface image;
    FVM_Gradient gradient;
    FVM_GradientStop stops[FVM_GRADIENT_MAX_STOPS];
    std::vector<unsigned char> pixels;
    double width, focal;
    double miter_limit; /* Selected outer join limit, copied with the paint. */
    int even_odd;
    bool antialias;
    FVM_StrokeCaps cap; /* First and last endpoint selectors. */
    unsigned join, spread, interpolation;
    unsigned long memory_limit;

    /* EN: Initialize ownership before copying data. / RU: Подготовить владение перед копированием. */
    Paint() : path(0), mesh(0), mesh_work(0), mesh_textured(false), group(0), deferred(0), frozen(0), opaque_crop(0),
        row_cache(0), halo_cache(0), projective(false) {}
    /* EN: Retire the copied path. / RU: Освободить скопированный контур. */
    ~Paint()
    {
        fvm_raster_cache_release(row_cache);
        delete opaque_crop;
        fvm_raster_cache_release(halo_cache);
        fvm_deferred_raster_release(deferred);
        delete frozen;
        fvm_path_destroy(path);
        fvm_graphics_mesh_destroy(mesh);
        delete group;
    }
};
}

/* EN: Fixed layers of a desktop whose table can be composed entirely from tiles.
 * RU: Неподвижные слои desktop, стол которого целиком собирается из плиток. */
struct DesktopPlanes
{
    RasterPlane stage; /* Opaque base under the panes. */
    RasterPlane front;   /* Original stationary foreground, before a camera is adopted. */
    RasterPlane rail;    /* Stationary foreground before the outline. */
    RasterPlane cover;   /* Stationary foreground after the outline. */
    RasterPlane outline; /* Cropped outline pixels at its adopted position. */
    int outline_x, outline_y; /* Outline origin in the stage raster. */
    double origin_x, origin_y; /* Current table origin after adoption. */
};


/* EN: One copied clip range, independent of the original VM object.
 * RU: Копия диапазона клипа без ссылки на исходный объект VM. */
struct ClipPaintSpan
{
    unsigned long id; /* Numeric clip identity on the capture owner. */
    size_t first;     /* First paint in this recording. */
    size_t end;       /* First paint after the clip's subtree. */
};

struct FVM_MovieRaster
{
    std::vector<Paint *> paints;
    std::vector<RasterMark> marks; /* Owner-copied ranges, with no heap edges. */
    fvm_detail::vector<ClipPaintSpan> clip_spans; /* Paint ranges copied for the debugger only. */
    bool record_clip_spans; /* Propagate clip capture to nested recording layers. */
    std::vector<PaneTile *> panes; /* Worker-built tiles in current painter order. */
    PaneTile *shelf_cards; /* Fixed card strip below the camera outline. */
    PaneTile *project_rows; /* Independent fixed result list used by the foreground. */
    DesktopPlanes *desktop; /* Optional fixed layers for reusable local placements. */
    FVM_RasterCache *pane_cache; /* Optional retained context bitmaps for pane paint prefixes. */
    const FVM_DesktopCapture *capture; /* Borrowed owner-only policy, cleared before transfer. */
    size_t reused_panes; /* Count of panes retained before visiting descendants. */
    size_t crop_hits;    /* Root count of crops retained before visiting descendants. */
    size_t *crop_count;  /* Root counter shared by owner-only nested captures. */
    bool reused_project_rows; /* The fixed result list used the previously displayed pixels. */
    size_t movable_panes;  /* End of both movable bands, below the fixed upper range. */
    size_t floating_start; /* First tile in the independently raised floating band. */
    size_t preview_tile; /* One plus the derived tile index for a transient recording. */
    RasterPlane preview_previous; /* Preserves pixels outside a clipped transient repaint. */
    FVM_RasterColor background;
    unsigned width, height;
    size_t bytes; /* Root storage charged to recording and nested mask layers. */
    size_t *budget_used; /* Points to the live root recording's aggregate bytes. */
    bool silhouette; /* Use filled geometry to mask the corresponding depth span. */
    bool isolated;   /* Alpha and Erase may change the enclosing offscreen layer. */
    fvm_detail::vector<FVM_MovieRaster *> masks; /* Own the synthetic mask recordings. */

    /* EN: Release all admitted commands. / RU: Освободить принятые команды. */
    ~FVM_MovieRaster()
    {
        fvm_raster_cache_release(pane_cache);
        delete desktop;
        delete shelf_cards;
        delete project_rows;
        for (size_t i = 0; i < panes.size(); ++i)
        {
            delete panes[i];
        }
        for (size_t i = 0; i < paints.size(); ++i)
        {
            delete paints[i];
        }
        for (size_t i = 0; i < masks.size(); ++i)
        {
            delete masks[i];
        }
    }
};

/* EN: Allocate an empty recording for these dimensions. / RU: Выделить запись для заданного размера. */
FVM_MovieRaster *fvm_movie_raster_create(unsigned width, unsigned height, FVM_RasterColor background)
{
    FVM_MovieRaster *job = new (std::nothrow) FVM_MovieRaster;
    if (job)
    {
        job->width = width;
        job->height = height;
        job->background = background;
        job->bytes = 0;
        job->budget_used = &job->bytes;
        job->silhouette = false;
        job->record_clip_spans = false;
        job->isolated = false;
        job->desktop = 0;
        job->pane_cache = 0;
        job->shelf_cards = 0;
        job->project_rows = 0;
        job->capture = 0;
        job->reused_panes = 0;
        job->crop_hits = 0;
        job->crop_count = &job->crop_hits;
        job->reused_project_rows = false;
        job->movable_panes = 0;
        job->floating_start = 0;
        job->preview_tile = 0;
    }
    return job;
}

/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" void fvm_movie_raster_destroy(FVM_MovieRaster *job) { delete job; }

/* EN: Admit and own a copied command, with room for its optional pixel source.
 * RU: Принять копию команды и учесть место для возможных исходных пикселей. */
static FVM_Result append(FVM_MovieRaster *job, const FVM_Path *path, size_t extra,
    PaintKind kind, double width, int even_odd, bool antialias, FVM_StrokeCaps cap, unsigned join, double miter_limit, Paint **out, size_t payload_charge = 0)
{
    const size_t points = fvm_path_count(path);
    if (points > max_recording_bytes / sizeof(FVM_PathCommand) || extra > max_recording_bytes || payload_charge > max_recording_bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t bytes = sizeof(Paint) + points * sizeof(FVM_PathCommand) + extra + payload_charge;
    if (bytes > max_recording_bytes - *job->budget_used)
    {
        return FVM_OUT_OF_MEMORY;
    }
    Paint *paint = new (std::nothrow) Paint;
    if (!paint)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result result = fvm_path_create(&paint->path);
    if (result == FVM_OK)
    {
        result = fvm_path_append(paint->path, path, 0);
    }
    if (result == FVM_OK)
    {
        try
        {
            paint->pixels.resize(extra);
            job->paints.push_back(paint);
        }
        catch (const std::bad_alloc &)
        {
            result = FVM_OUT_OF_MEMORY;
        }
    }
    if (result != FVM_OK)
    {
        delete paint;
        return result;
    }
    paint->kind = kind;
    paint->width = width;
    paint->even_odd = even_odd;
    paint->antialias = antialias;
    paint->cap = cap;
    paint->join = join;
    paint->miter_limit = miter_limit;
    *job->budget_used += bytes;
    *out = paint;
    return FVM_OK;
}

/* EN: Copy solid paint and stroke selectors. / RU: Скопировать цвет и параметры обводки. */
FVM_Result fvm_movie_raster_path(FVM_MovieRaster *job, const FVM_Path *path, FVM_RasterColor color,
    double width, int rule, bool aa, FVM_StrokeCaps cap, unsigned join, double miter_limit)
{
    if (job->silhouette)
    {
        if (width > 0)
        {
            return FVM_OK;
        }
        const FVM_RasterColor opaque = {255, 255, 255, 255};
        color = opaque;
    }
    Paint *paint;
    FVM_Result result = append(job, path, 0, Solid, width, rule, aa, cap, join, miter_limit, &paint);
    if (result == FVM_OK)
    {
        paint->color = color;
    }
    return result;
}

/* EN: Keep a private copy of sampled source pixels. / RU: Сохранить отдельную копию исходных пикселей. */
FVM_Result fvm_movie_raster_bitmap(FVM_MovieRaster *job, const FVM_Path *path,
    const FVM_BitmapPaint *style, double width, int rule, bool aa, FVM_StrokeCaps cap, unsigned join,
    FVM_DeferredRaster *deferred, double miter_limit, const FVM_ProjectivePaintMap *projection)
{
    if (projection && (width || !fvm_projective_paint_map_valid(*projection)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (job->silhouette)
    {
        const FVM_RasterColor opaque = {255, 255, 255, 255};
        return fvm_movie_raster_path(job, path, opaque, width, rule, aa, cap, join, miter_limit);
    }
    Paint *paint;
    const FVM_RasterSurface &source = *style->source;
    const size_t stride = (size_t)source.width * 4;
    FVM_Result result = append(job, path, deferred ? 0 : stride * source.height, Bitmap, width, rule, aa, cap, join, miter_limit, &paint);
    if (result == FVM_OK)
    {
        paint->projective = projection != 0;
        if (projection)
        {
            paint->projection = *projection;
        }
        paint->bitmap = *style;
        paint->image = source;
        paint->image.stride = stride;
        paint->bitmap.source = &paint->image;
        if (deferred)
        {
            fvm_deferred_raster_retain(deferred);
            paint->deferred = deferred;
        }
        else
        {
            paint->image.pixels = &paint->pixels[0];
            for (unsigned y = 0; y < source.height; ++y)
            {
                std::memcpy(paint->image.pixels + y * stride, source.pixels + y * source.stride, stride);
            }
        }
    }
    return result;
}


/* EN: Keep native mesh and texture snapshots independent of the VM heap.
 * RU: Хранить снимки mesh и текстуры независимо от кучи VM. */
extern "C" FVM_Result fvm_movie_raster_mesh(FVM_MovieRaster *job, const FVM_GraphicsMesh *mesh,
    FVM_RasterColor solid, const FVM_BitmapPaint *bitmap, unsigned long max_work)
{
    if (!job || !max_work || max_work > FVM_GRAPHICS_MESH_MAX_RASTER_WORK ||
        fvm_graphics_mesh_validate_style(mesh, bitmap) != FVM_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (job->silhouette)
    {
        const FVM_RasterColor opaque = {255, 255, 255, 255};
        solid = opaque;
        bitmap = 0;
    }
    const size_t count = fvm_graphics_mesh_count(mesh);
    if (!count)
    {
        return FVM_OK;
    }
    /* EN: Bound both copied mesh and its outline before allocating.
     * RU: Ограничить копии mesh и контура до выделения. */
    const size_t mesh_bytes = count * sizeof(FVM_GraphicsMeshTriangle) + 128U;
    const size_t stride = bitmap ? static_cast<size_t>(bitmap->source->width) * 4U : 0;
    const size_t texture_bytes = bitmap ? stride * bitmap->source->height : 0;
    const size_t bytes = sizeof(Paint) + mesh_bytes + texture_bytes + count * 4U * sizeof(FVM_PathCommand);
    if (bytes > max_recording_bytes - *job->budget_used)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_GraphicsMesh *snapshot = 0;
    FVM_Path *outline = 0;
    const FVM_Affine identity = {1, 0, 0, 1, 0, 0};
    FVM_Result result = fvm_graphics_mesh_copy_affine(mesh, &identity, &snapshot);
    if (result == FVM_OK)
    {
        result = fvm_graphics_mesh_outline(snapshot, &outline);
    }
    Paint *paint = 0;
    if (result == FVM_OK)
    {
        result = append(job, outline, texture_bytes, Mesh, 0, 0, false,
            FVM_STROKE_CAP_ROUND, FVM_STROKE_JOIN_ROUND, FVM_STROKE_MITER_DEFAULT_LIMIT,
            &paint, mesh_bytes);
    }
    fvm_path_destroy(outline);
    if (result != FVM_OK)
    {
        fvm_graphics_mesh_destroy(snapshot);
        return result;
    }
    paint->mesh = snapshot;
    paint->mesh_work = max_work;
    paint->color = solid;
    paint->mesh_textured = bitmap != 0;
    if (bitmap)
    {
        paint->bitmap = *bitmap;
        paint->image = *bitmap->source;
        paint->image.pixels = &paint->pixels[0];
        paint->image.stride = stride;
        paint->bitmap.source = &paint->image;
        for (unsigned int y = 0; y < paint->image.height; ++y)
        {
            std::memcpy(paint->image.pixels + y * stride, bitmap->source->pixels + y * bitmap->source->stride, stride);
        }
    }
    return FVM_OK;
}


/* EN: Copy the style and stops while they are borrowed. / RU: Скопировать заимствованные параметры и цвета. */
FVM_Result fvm_movie_raster_gradient(FVM_MovieRaster *job, const FVM_Path *path,
    const FVM_Gradient *style, double width, int rule, unsigned spread, unsigned interpolation,
    double focal, bool aa, FVM_StrokeCaps cap, unsigned join, double miter_limit,
    const FVM_ProjectivePaintMap *projection)
{
    if (projection && (width || !fvm_projective_paint_map_valid(*projection)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (job->silhouette)
    {
        const FVM_RasterColor opaque = {255, 255, 255, 255};
        return fvm_movie_raster_path(job, path, opaque, width, rule, aa, cap, join, miter_limit);
    }
    Paint *paint;
    FVM_Result result = append(job, path, 0, Gradient, width, rule, aa, cap, join, miter_limit, &paint);
    if (result == FVM_OK)
    {
        paint->projective = projection != 0;
        if (projection)
        {
            paint->projection = *projection;
        }
        paint->gradient = *style;
        std::memcpy(paint->stops, style->stops, style->count * sizeof(*style->stops));
        paint->gradient.stops = paint->stops;
        paint->spread = spread;
        paint->interpolation = interpolation;
        paint->focal = focal;
    }
    return result;
}

/* EN: Keep shaped glyph or selection geometry and its clip. / RU: Сохранить контуры текста или выделения и отсечение. */
FVM_Result fvm_movie_raster_text(FVM_MovieRaster *job, const FVM_Path *path, const FVM_Affine &matrix,
    const FVM_TextFieldScrollInfo &viewport, FVM_RasterColor color, bool aa, unsigned long limit,
    FVM_RasterCache *row_cache, const fvm_detail::vector<size_t> *row_ends, FVM_RasterCache *halo)
{
    Paint *paint;
    FVM_Result result = append(job, path, 0, Text, 0, 0, aa, 0, 0, FVM_STROKE_MITER_DEFAULT_LIMIT, &paint);
    if (result == FVM_OK)
    {
        paint->matrix = matrix;
        paint->viewport = viewport;
        const FVM_RasterColor opaque = {255, 255, 255, 255};
        paint->color = job->silhouette ? opaque : color;
        paint->memory_limit = limit;
        if (row_cache && row_ends && !row_ends->empty())
        {
            const size_t bytes = row_ends->size() * sizeof(size_t);
            if (bytes <= fvm_movie_raster_available(job))
            {
                try
                {
                    paint->row_ends = *row_ends;
                    fvm_raster_cache_retain(row_cache);
                    paint->row_cache = row_cache;
                    if (halo)
                    {
                        fvm_raster_cache_retain(halo);
                        paint->halo_cache = halo;
                    }
                    *job->budget_used += bytes;
                }
                catch (const std::bad_alloc &)
                {
                    /* EN: Optional row hints cannot prevent vector replay.
                     * RU: Необязательные метки строк не препятствуют выводу контура. */
                }
            }
        }
    }
    return result;
}

/* EN: Read current paint count during owner capture.
 * RU: Прочитать число команд во время записи владельцем. */
/* EN: Read extent without touching any managed heap state.
 * RU: Прочитать размеры без обращения к управляемой куче. */
bool fvm_movie_raster_extent(const FVM_MovieRaster *job, unsigned int &width, unsigned int &height)
{
    if (!job)
    {
        return false;
    }
    width = job->width;
    height = job->height;
    return true;
}


size_t fvm_movie_raster_count(const FVM_MovieRaster *job)
{
    return job ? job->paints.size() : 0;
}


#include "movie_raster_retained.inc"


/* EN: Own an optional tile-local copy of one path. / RU: Владеть копией пути в координатах плитки. */
struct PaintPath
{
    FVM_Path *owned; /* Null when replay can use the original coordinates. */
    PaintPath() : owned(0) {}
    ~PaintPath() { fvm_path_destroy(owned); }
};


/* EN: Replay a masked group with the same viewport and a shared scratch budget.
 * RU: Отрисовать группу с тем же преобразованием и общим лимитом временных буферов. */
static FVM_Result draw_group(const PaintGroup &, FVM_RasterSurface *, int x, int y, size_t *budget, bool in_layer, FVM_RasterShaderPoll *poll);
static bool draw_retained_crop(const Paint &, FVM_RasterSurface *, int, int, size_t *, bool, FVM_RasterShaderPoll *);
static void copy_opaque_crop(FVM_RasterSurface &, const FVM_RasterSurface &, int x, int y);


/* EN: Replay an immutable command after an integer change of raster origin.
 * RU: Отрисовать неизменяемую команду с целочисленным сдвигом начала растера. */
static FVM_Result draw(const Paint &p, FVM_RasterSurface *s, int x = 0, int y = 0, size_t *budget = 0, bool in_layer = false,
    FVM_RasterShaderPoll *poll = 0, bool parallel_text = true)
{
#ifndef FVM_HAS_AGG
    (void)parallel_text;
#endif
    if (p.kind == Group)
    {
        if (p.opaque_crop && draw_retained_crop(p, s, x, y, budget, in_layer, poll))
        {
            return FVM_OK;
        }
        return draw_group(*p.group, s, x, y, budget, in_layer, poll);
    }
    if (p.kind == FrozenPane)
    {
        if (p.opaque_crop)
        {
            copy_opaque_crop(*s, p.frozen->surface, p.frozen_x + x, p.frozen_y + y);
        }
        else
        {
            fvm_raster_over(s, &p.frozen->surface, p.frozen_x + x, p.frozen_y + y);
        }
        return FVM_OK;
    }
    const FVM_Path *path = p.path;
    PaintPath shifted;
    if ((x || y) && p.kind != Text && p.kind != Mesh)
    {
        const FVM_Affine offset = {1, 0, 0, 1, (double)x, (double)y};
        FVM_Result result = fvm_path_create(&shifted.owned);
        if (result == FVM_OK)
        {
            result = fvm_path_append(shifted.owned, path, &offset);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        path = shifted.owned;
    }
    switch (p.kind)
    {
    case Group:
    case FrozenPane:
        return FVM_ERROR; /* These kinds dispatch before path shifting. */
    case Mesh:
    {
        const FVM_BitmapPaint *bitmap = p.mesh_textured ? &p.bitmap : 0;
        if (!x && !y)
        {
            return fvm_graphics_mesh_draw(p.mesh, s, p.color, bitmap, p.mesh_work);
        }
        const FVM_Affine offset = {1, 0, 0, 1, static_cast<double>(x), static_cast<double>(y)};
        FVM_GraphicsMesh *shifted_mesh = 0;
        FVM_Result result = fvm_graphics_mesh_copy_affine(p.mesh, &offset, &shifted_mesh);
        if (result == FVM_OK)
        {
            result = fvm_graphics_mesh_draw(shifted_mesh, s, p.color, bitmap, p.mesh_work);
        }
        fvm_graphics_mesh_destroy(shifted_mesh);
        return result;
    }
    case Solid:
        return fvm_path_draw_quality(path, s, p.color, p.width, p.even_odd, p.antialias, p.cap, p.join, p.miter_limit);
    case Bitmap:
    {
        FVM_BitmapPaint style = p.bitmap;
        FVM_RasterSurface source;
        if (p.deferred)
        {
            FVM_Result result = fvm_deferred_raster_surface(p.deferred, &source);
            if (result != FVM_OK)
            {
                return result;
            }
            style.source = &source;
        }
        /* EN: A cropped replay translates the path, not its local paint.
         * RU: При replay плитки сдвигается контур, не локальная заливка. */
        if (p.projective)
        {
            return fvm_path_draw_projective_bitmap(path, s, &style, &p.projection,
                -x, -y, p.even_odd, p.antialias ? 1 : 0);
        }
        style.matrix.x0 += x;
        style.matrix.y0 += y;
        return fvm_path_bitmap_paint_quality(path, s, &style, p.width, p.even_odd, p.antialias, p.cap, p.join, p.miter_limit);
    }
    case Gradient:
    {
        FVM_Gradient style = p.gradient;
        if (p.projective)
        {
            return fvm_path_draw_projective_gradient(path, s, &style, &p.projection,
                -x, -y, p.even_odd, p.spread, p.interpolation, p.focal, p.antialias ? 1 : 0);
        }
        style.matrix.x0 += x;
        style.matrix.y0 += y;
        return fvm_path_gradient_focal_quality(path, s, &style, p.width, p.even_odd, p.spread,
            p.interpolation, p.focal, p.antialias, p.cap, p.join, p.miter_limit);
    }
    case Text:
    {
        FVM_Affine matrix = p.matrix;
        matrix.x0 += x;
        matrix.y0 += y;
#ifdef FVM_HAS_AGG
        if (fvm_paint_text_rows(p.row_cache, p.row_ends, path, matrix, p.viewport,
            p.color, p.antialias, p.memory_limit, s, parallel_text, p.halo_cache) == FVM_OK)
        {
            return FVM_OK;
        }
#endif
        return fvm_paint_text_tile(p.antialias, p.memory_limit, path, matrix, p.viewport, p.color, s);
    }
    }
    return FVM_ERROR;
}


/* EN: Fill one validated target with its stage or transparent background.
 * RU: Заполнить проверенный слой цветом сцены или прозрачностью. */
static void clear(FVM_RasterSurface *surface, FVM_RasterColor color)
{
    for (unsigned y = 0; y < surface->height; ++y)
    {
        unsigned char *pixel = surface->pixels + y * surface->stride;
        for (unsigned x = 0; x < surface->width; ++x, pixel += 4)
        {
            pixel[0] = color.r;
            pixel[1] = color.g;
            pixel[2] = color.b;
            pixel[3] = color.a;
        }
    }
}
/* EN: Replay an ordered recording over existing pixels with a possible tile offset.
 * RU: Отрисовать запись поверх существующих пикселей с возможным смещением плитки. */
static FVM_Result replay(const FVM_MovieRaster *job, FVM_RasterSurface *surface, int x, int y, size_t *budget,
    FVM_RasterShaderPoll *poll = 0)
{
    FVM_Result result = poll ? poll->status : FVM_OK;
    for (size_t i = 0; result == FVM_OK && i < job->paints.size(); ++i)
    {
        result = draw(*job->paints[i], surface, x, y, budget, job->isolated, poll);
    }
    return result;
}

#include "movie_raster_groups.inc"
#include "movie_raster_opaque_crop.inc"
#include "movie_raster_debug.inc"
#include "movie_raster_host_layer.inc"
#include "movie_raster_preview.inc"
#include "movie_raster_surface.inc"
#include "movie_raster_model.inc"

#include "movie_raster_camera_bounds.inc"
#include "movie_raster_tiles.inc"
#include "movie_raster_overlay.inc"
#include "movie_raster_ink.inc"
#include "movie_raster_desktop_draw.inc"
#include "movie_raster_drag.inc"
#include "movie_raster_camera.inc"
