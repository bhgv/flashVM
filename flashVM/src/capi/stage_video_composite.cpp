/* Copyright (c) 2026 bhgv
 * EN: Composite bounded native video snapshots beneath the ordinary display list.
 * RU: Наложение ограниченных нативных видеокадров под обычным списком сцены.
 */
#include "../core/runtime.hpp"
#include "../render/raster_blit.h"
#include "flashvm/affine.h"
#include <cfloat>
#include <cmath>

namespace
{

/* EN: Validated per-plane paint plan, valid during this synchronous call only.
 * RU: Проверенная команда плоскости, действительна только в синхронном вызове. */
struct PlaneDraw
{
    const FVM_StageVideoSource *source;   /* Borrowed immutable snapshot / Снимок. */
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


/* EN: Bound one plane before any destination write. Absent or hidden planes
 * are successful no-ops; an unrepresentable visible placement fails preflight.
 * RU: Ограничить плоскость до записи. Скрытая/пустая — успешный пропуск,
 * непредставимая видимая геометрия — отказ предварительной проверки. */
FVM_Result plan_plane(const FVM_StageVideoHost &host, unsigned int index, const FVM_Affine &view,
                      const FVM_RasterSurface &dst, PlaneDraw &plan)
{
    plan.source = 0;
    const FVM_StageVideoPlane &plane = host.planes[index];
    const FVM_StageVideoPlacement &p = plane.placement;
    if (plane.source < 0 || p.width == 0 || p.height == 0)
    {
        return FVM_OK;
    }
    const FVM_StageVideoSource &source = host.sources[plane.source];
    if (source.status != FVM_OK)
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
    /* EN: Crop a normalized source interval of width 1/zoom. Pan distributes
     * the unused source extent from the first to the last edge.
     * RU: Выбрать интервал 1/zoom; pan распределяет остаток от первой до
     * последней границы источника. */
    plan.span_x = 1.0 / plane.sampling.zoom_x;
    plan.span_y = 1.0 / plane.sampling.zoom_y;
    plan.crop_x = (1.0 - plan.span_x) * (plane.sampling.pan_x + 1.0) * 0.5;
    plan.crop_y = (1.0 - plan.span_y) * (plane.sampling.pan_y + 1.0) * 0.5;
    plan.right = right;
    plan.bottom = bottom;
    plan.left_pixel = xmin <= 0 ? 0U : static_cast<unsigned int>(std::floor(xmin));
    plan.top_pixel = ymin <= 0 ? 0U : static_cast<unsigned int>(std::floor(ymin));
    plan.right_pixel = xmax >= dst.width ? dst.width : static_cast<unsigned int>(std::ceil(xmax));
    plan.bottom_pixel = ymax >= dst.height ? dst.height : static_cast<unsigned int>(std::ceil(ymax));
    plan.source = &source;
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
    const FVM_StageVideoSource &source = *plan.source;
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
                const unsigned int u = sample_index(sx, p.x, p.width, plan.crop_x, plan.span_x, source.width);
                const unsigned int v = sample_index(sy, p.y, p.height, plan.crop_y, plan.span_y, source.height);
                const size_t offset = (static_cast<size_t>(v) * source.width + u) * 4U;
                fvm_raster_over_pixel(pixel, source.pixels + offset);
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
        if (!plan.source)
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
