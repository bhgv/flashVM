/* Copyright (c) 2026 bhgv
 * EN: Composite bounded native video and 3D snapshots beneath the display list.
 * RU: Наложение ограниченных нативных видеокадров и 3D под списком сцены.
 */
#include "../core/runtime.hpp"
#include "../render/raster_blit.h"
#include "flashvm/affine.h"
#include <cfloat>
#include <cstddef>
#include <cmath>
#include <cstdlib>
#include "flashvm/stage3d.h"
#include "flashvm/stage.h"
#include "flashvm/movieclip.h"
#include "../avm2/stage3d_objects.hpp"

namespace
{


/* EN: Validated per-plane paint plan, valid during this synchronous call only.
 * RU: Проверенная команда плоскости, действительна только в синхронном вызове. */
struct PlaneDraw
{
    const unsigned char *pixels;         /* Borrowed immutable RGBA8 / Снимок. */
    std::ptrdiff_t column_step;          /* Byte delta for +u / Шаг по столбцам. */
    std::ptrdiff_t row_step;             /* Byte delta for +v / Шаг по строкам. */
    unsigned int source_width;           /* Source columns / Столбцы источника. */
    unsigned int source_height;          /* Source rows / Строки источника. */
    bool active;                         /* Nonempty covered bounds / Непустая область. */
    bool opaque;                         /* Ignore sampled alpha / Игнорировать alpha. */
    FVM_StageVideoPlacement position;     /* Logical rectangle / Положение. */
    double crop_x;                       /* Normalized first source column / Начало crop X. */
    double crop_y;                       /* Normalized first source row / Начало crop Y. */
    double span_x;                       /* Normalized source width / Ширина crop. */
    double span_y;                       /* Normalized source height / Высота crop. */
    double right;                        /* Exclusive logical right / Правая граница. */
    double bottom;                       /* Exclusive logical bottom / Нижняя граница. */
    unsigned int left_pixel;             /* Inclusive raster column / Столбец. */
    unsigned int top_pixel;              /* Inclusive raster row / Строка. */
    unsigned int right_pixel;            /* Exclusive raster column / Столбец. */
    unsigned int bottom_pixel;           /* Exclusive raster row / Строка. */
};


/* EN: Check both infinity and NaN using portable C++98 comparisons.
 * RU: Проверить бесконечность и NaN средствами C++98. */
bool finite_number(double value)
{
    return value >= -DBL_MAX && value <= DBL_MAX;
}


/* EN: Check all matrix fields, excluding no exceptional values.
 * RU: Проверить все компоненты матрицы на конечность. */
bool finite_affine(const FVM_Affine &m)
{
    return finite_number(m.xx) && finite_number(m.xy) &&
        finite_number(m.yx) && finite_number(m.yy) &&
        finite_number(m.x0) && finite_number(m.y0);
}


/* EN: Transform a point and reject intermediate overflow before publishing.
 * RU: Преобразовать точку и отвергнуть переполнение до публикации. */
bool transform(const FVM_Affine &m, double x, double y, double &out_x, double &out_y)
{
    out_x = m.xx * x + m.xy * y + m.x0;
    out_y = m.yx * x + m.yy * y + m.y0;
    return finite_number(out_x) && finite_number(out_y);
}


/* EN: Validate a host-owned surface; stride times height must fit size_t.
 * RU: Проверить растр хоста; stride * height должен помещаться в size_t. */
bool valid_surface(const FVM_RasterSurface &dst)
{
    return dst.pixels && dst.width && dst.height &&
        dst.width <= FVM_STAGE_VIDEO_MAX_RASTER_SIDE && dst.height <= FVM_STAGE_VIDEO_MAX_RASTER_SIDE &&
        dst.stride >= static_cast<size_t>(dst.width) * 4U &&
        dst.stride <= static_cast<size_t>(-1) / dst.height;
}


/* EN: Construct a finite inverse and check extreme raster pixel coordinates.
 * RU: Построить конечную обратную матрицу и проверить углы растра. */
bool inverse_view(const FVM_Affine &view, const FVM_RasterSurface &dst, FVM_Affine &inverse)
{
    const double determinant = view.xx * view.yy - view.xy * view.yx;
    if (!finite_affine(view) || !finite_number(determinant) || determinant == 0 ||
        fvm_affine_invert(&view, &inverse) != FVM_OK || !finite_affine(inverse))
    {
        return false;
    }
    for (unsigned int i = 0; i < 4U; ++i)
    {
        double x, y;
        if (!transform(inverse, i & 1U ? dst.width : 0U, i & 2U ? dst.height : 0U, x, y))
        {
            return false;
        }
    }
    return true;
}


/* EN: Bound a common StageVideo/Stage3D rectangle before writing pixels.
 * RU: Ограничить общий прямоугольник StageVideo/Stage3D до записи пикселей. */
FVM_Result plan_geometry(const FVM_StageVideoPlacement &p, const FVM_Affine &view,
                         const FVM_RasterSurface &dst, PlaneDraw &plan)
{
    plan.active = false;
    if (p.width == 0 || p.height == 0)
    {
        return FVM_OK;
    }
    const double right = p.x + p.width;
    const double bottom = p.y + p.height;
    if (!finite_number(right) || !finite_number(bottom))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (right <= p.x || bottom <= p.y)
    {
        return FVM_OK;
    }
    double xmin = DBL_MAX, ymin = DBL_MAX, xmax = -DBL_MAX, ymax = -DBL_MAX;
    for (unsigned int i = 0; i < 4U; ++i)
    {
        double x, y;
        if (!transform(view, i & 1U ? right : p.x, i & 2U ? bottom : p.y, x, y))
        {
            return FVM_INVALID_ARGUMENT;
        }
        xmin = x < xmin ? x : xmin;
        ymin = y < ymin ? y : ymin;
        xmax = x > xmax ? x : xmax;
        ymax = y > ymax ? y : ymax;
    }
    if (xmin >= dst.width || ymin >= dst.height || xmax <= 0 || ymax <= 0)
    {
        return FVM_OK;
    }
    plan.position = p;
    plan.right = right;
    plan.bottom = bottom;
    plan.left_pixel = xmin <= 0 ? 0U : static_cast<unsigned int>(std::floor(xmin));
    plan.top_pixel = ymin <= 0 ? 0U : static_cast<unsigned int>(std::floor(ymin));
    plan.right_pixel = xmax >= dst.width ? dst.width : static_cast<unsigned int>(std::ceil(xmax));
    plan.bottom_pixel = ymax >= dst.height ? dst.height : static_cast<unsigned int>(std::ceil(ymax));
    plan.active = true;
    return FVM_OK;
}


/* EN: Resolve one video snapshot and its pan/zoom after the shared bounds.
 * RU: Выбрать видеоснимок и его pan/zoom после общих границ. */
FVM_Result plan_plane(const FVM_StageVideoHost &host, unsigned int index, const FVM_Affine &view,
                      const FVM_RasterSurface &dst, PlaneDraw &plan)
{
    plan.active = false;
    const FVM_StageVideoPlane &plane = host.planes[index];
    if (plane.source < 0)
    {
        return FVM_OK;
    }
    const FVM_StageVideoSource &source = host.sources[plane.source];
    if (source.status != FVM_OK)
    {
        return FVM_OK;
    }
    const FVM_Result result = plan_geometry(plane.placement, view, dst, plan);
    if (result != FVM_OK || !plan.active)
    {
        return result;
    }
    plan.opaque = false;
    plan.pixels = source.pixels;
    /* EN: Rotate once by choosing the displayed origin and signed byte steps.
     * RU: Задать поворот выбором начала и знаковых шагов один раз для кадра. */
    const int angle = host.angle(index);
    const bool sideways = angle == 90 || angle == 270;
    const std::ptrdiff_t stride = source.width * 4U;
    plan.source_width = sideways ? source.height : source.width;
    plan.source_height = sideways ? source.width : source.height;
    if (angle == 90 || angle == 180)
    {
        plan.pixels += (source.height - 1) * stride;
    }
    if (angle == 180 || angle == 270)
    {
        plan.pixels += stride - 4;
    }
    plan.column_step = sideways ? (angle == 90 ? -stride : stride) : (angle == 180 ? -4 : 4);
    plan.row_step = sideways ? (angle == 90 ? 4 : -4) : (angle == 180 ? -stride : stride);
    /* EN: Crop a normalized source interval of width 1/zoom.
     * RU: Выбрать нормализованный интервал ширины 1/zoom. */
    plan.span_x = 1.0 / plane.sampling.zoom_x;
    plan.span_y = 1.0 / plane.sampling.zoom_y;
    plan.crop_x = (1.0 - plan.span_x) * (plane.sampling.pan_x + 1.0) * 0.5;
    plan.crop_y = (1.0 - plan.span_y) * (plane.sampling.pan_y + 1.0) * 0.5;
    return FVM_OK;
}


/* EN: Map an inside logical coordinate to a valid source index, including
 * rounding at the exclusive edge. Caller has validated the source extent.
 * RU: Индекс источника для внутренней координаты с учётом округления
 * на правой границе. Размер источника уже проверен при публикации. */
unsigned int sample_index(double coordinate, double origin, double extent,
                          double crop, double span, unsigned int count)
{
    const double sample = (crop + ((coordinate - origin) / extent) * span) * count;
    return sample >= count ? count - 1U : static_cast<unsigned int>(sample);
}


/* EN: Sample only pixel centers inside the logical rectangle. A viewport
 * rotation/shear is clipped by inverse mapping, not by its bounding box.
 * RU: Выбирать центры только внутри логического прямоугольника. При
 * повороте/сдвиге отсечение по обратной матрице, не по bounding box. */
void paint_plane(const PlaneDraw &plan, const FVM_Affine &inverse, FVM_RasterSurface &dst)
{
    const FVM_StageVideoPlacement &p = plan.position;
    for (unsigned int y = plan.top_pixel; y < plan.bottom_pixel; ++y)
    {
        unsigned char *pixel = dst.pixels + y * dst.stride + plan.left_pixel * 4U;
        for (unsigned int x = plan.left_pixel; x < plan.right_pixel; ++x, pixel += 4U)
        {
            double sx, sy;
            if (transform(inverse, x + 0.5, y + 0.5, sx, sy) &&
                sx >= p.x && sx < plan.right && sy >= p.y && sy < plan.bottom)
            {
                const unsigned int u = sample_index(sx, p.x, p.width, plan.crop_x, plan.span_x, plan.source_width);
                const unsigned int v = sample_index(sy, p.y, p.height, plan.crop_y, plan.span_y, plan.source_height);
                const unsigned char *source = plan.pixels +
                    static_cast<std::ptrdiff_t>(u) * plan.column_step +
                    static_cast<std::ptrdiff_t>(v) * plan.row_step;
                if (plan.opaque)
                {
                    /* EN: Historical Stage3D rectangles occlude the layers behind them.
                     * RU: Исторические прямоугольники Stage3D закрывают задние слои. */
                    pixel[0] = source[0];
                    pixel[1] = source[1];
                    pixel[2] = source[2];
                    pixel[3] = 255;
                }
                else
                {
                    fvm_raster_over_pixel(pixel, source);
                }
            }
        }
    }
}
}


/* EN/RU: Public contract in flashvm/stage_video.h. / Контракт в stage_video.h. */
extern "C" FVM_Result fvm_stage_video_composite(FVM_Context *context, FVM_RasterSurface *dst,
                                               const FVM_Affine *view)
{
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing ||
        !dst || !view || !valid_surface(*dst))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Affine inverse;
    if (!inverse_view(*view, *dst, inverse))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_StageVideoHost &host = context->stage_video;
    PlaneDraw plans[FVM_STAGE_VIDEO_MAX_PLANES];
    unsigned int count = 0;
    for (unsigned int i = 0; i < host.count; ++i)
    {
        PlaneDraw plan;
        const FVM_Result result = plan_plane(host, i, *view, *dst, plan);
        if (result != FVM_OK)
        {
            return result;
        }
        if (!plan.active)
        {
            continue;
        }
        /* EN: Stable insertion: equal depths keep their original index order.
         * RU: Устойчивая вставка: равные глубины сохраняют порядок индексов. */
        unsigned int next = count;
        while (next && plans[next - 1U].position.depth > plan.position.depth)
        {
            plans[next] = plans[next - 1U];
            --next;
        }
        plans[next] = plan;
        ++count;
    }
    for (unsigned int i = 0; i < count; ++i)
    {
        paint_plane(plans[i], inverse, *dst);
    }
    return FVM_OK;
}


namespace
{


/* EN: Preflight and snapshot one selected front. Caller owns snapshot on
 * success or failure; all destination writes wait until every plane succeeds.
 * RU: Проверить и снять один front. Снимком владеет вызывающий при успехе
 * и отказе; записи назначения только после успеха всех слоёв. */
FVM_Result plan_stage3d(FVM_Context *context, unsigned int index, int alpha,
    const FVM_Affine &view, const FVM_RasterSurface &dst, PlaneDraw &plan,
    unsigned char *&snapshot)
{
    plan.active = false;
    FVM_GraphicsDeviceInfo info;
    info.struct_size = sizeof(info);
    FVM_Result result = fvm_stage3d_info(context, index, &info);
    if (result == FVM_NOT_FOUND)
    {
        return FVM_OK;
    }
    if (result != FVM_OK || info.lost || !info.width || !info.height || !info.present_id)
    {
        return result;
    }
    bool visible = false;
    FVM_StageVideoPlacement position;
    position.width = info.width;
    position.height = info.height;
    if (!fvm_avm2::stage3d_placement(context, index, position.x, position.y, visible,
        position.width, position.height) ||
        !visible || !finite_number(position.x) || !finite_number(position.y))
    {
        return FVM_OK;
    }
    position.depth = static_cast<int>(index);
    result = plan_geometry(position, view, dst, plan);
    if (result != FVM_OK || !plan.active)
    {
        return result;
    }
    /* EN: Read only front into bounded scratch before touching the raster.
     * RU: Читать только front в ограниченный scratch, до записи в растр. */
    const size_t bytes = static_cast<size_t>(info.width) * info.height * 4U;
    snapshot = static_cast<unsigned char *>(std::malloc(bytes));
    if (!snapshot)
    {
        return FVM_OUT_OF_MEMORY;
    }
    result = fvm_stage3d_readback(context, index, snapshot, bytes);
    if (result == FVM_OK)
    {
        plan.opaque = alpha == 0;
        plan.pixels = snapshot;
        plan.column_step = 4;
        plan.row_step = info.width * 4U;
        plan.source_width = info.width;
        plan.source_height = info.height;
        plan.crop_x = 0;
        plan.crop_y = 0;
        plan.span_x = 1;
        plan.span_y = 1;
    }
    return result;
}
}


/* EN/RU: See flashvm/stage3d.h. / См. flashvm/stage3d.h. */
extern "C" FVM_Result fvm_stage3d_composite(FVM_Context *context, FVM_RasterSurface *dst,
    const FVM_Affine *view)
{
    if (!context || !dst || !view || !valid_surface(*dst))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Affine inverse;
    if (!inverse_view(*view, *dst, inverse))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned int count = 0;
    int alpha = 0;
    FVM_Result result = fvm_stage3d_get_config(context, &count, &alpha);
    if (result != FVM_OK)
    {
        return result;
    }
    PlaneDraw plans[FVM_STAGE3D_MAX_PLANES];
    unsigned char *snapshots[FVM_STAGE3D_MAX_PLANES] = {0};
    for (unsigned int index = 0; index < count && result == FVM_OK; ++index)
    {
        result = plan_stage3d(context, index, alpha, *view, *dst, plans[index], snapshots[index]);
    }
    if (result == FVM_OK)
    {
        /* EN: FlashVM draws increasing index, with larger indices in front.
         * RU: FlashVM рисует по возрастанию индекса; большие номера спереди. */
        for (unsigned int index = 0; index < count; ++index)
        {
            if (plans[index].active)
            {
                paint_plane(plans[index], inverse, *dst);
            }
        }
    }
    for (unsigned int index = 0; index < count; ++index)
    {
        std::free(snapshots[index]);
    }
    return result;
}


/* EN/RU: Public contract in flashvm/stage.h. / Договор в flashvm/stage.h. */
extern "C" FVM_Result fvm_stage_render_frame(FVM_Context *context, FVM_Object *clip,
    FVM_RasterSurface *dst, const FVM_Affine *view, FVM_RasterColor fallback)
{
    if (!context || !clip || context->swf_root != clip || !dst || !view || !valid_surface(*dst) ||
        context->destroying || context->gc_collecting || context->gc_releasing ||
        context->swf_advancing || context->swf_importing || context->avm2_running ||
        context->avm2_loading || context->script_depth)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Affine inverse;
    if (!inverse_view(*view, *dst, inverse))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result result = fvm_stage_get_background(context, &fallback);
    if (result != FVM_OK && result != FVM_NOT_FOUND)
    {
        return result;
    }
    /* EN: Fill the complete viewport, but never overwrite row padding.
     * RU: Заполнить весь viewport, не перезаписывая padding строк. */
    for (unsigned int y = 0; y < dst->height; ++y)
    {
        unsigned char *pixel = dst->pixels + y * dst->stride;
        for (unsigned int x = 0; x < dst->width; ++x, pixel += 4U)
        {
            pixel[0] = fallback.r;
            pixel[1] = fallback.g;
            pixel[2] = fallback.b;
            pixel[3] = fallback.a;
        }
    }
    result = fvm_stage_video_composite(context, dst, view);
    if (result == FVM_OK)
    {
        result = fvm_stage3d_composite(context, dst, view);
    }
    if (result == FVM_OK)
    {
        result = fvm_movieclip_render_view(context, clip, dst, view);
    }
    return result;
}
