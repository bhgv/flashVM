/* Copyright (c) 2026 bhgv
 * EN: Deterministic reference triangle raster, shared texture and RGBA helpers.
 * RU: Детерминированный эталонный растр треугольников, общие texture и RGBA.
 */
#include "graphics_mesh_internal.hpp"
#include "../details/vector.hpp"
#include "../render/raster_blit.h"
#include <cmath>
#include <climits>
#include <cstring>
#include <new>

namespace
{
/* EN: Match the existing bitmap-paint surface and stride limits.
 * RU: Соблюдать существующие лимиты поверхности и stride bitmap paint. */
bool surface(const FVM_RasterSurface *s)
{
    return s && s->pixels && s->width && s->height && s->width <= 4096 &&
        s->height <= 4096 && s->stride >= static_cast<size_t>(s->width) * 4 &&
        s->stride <= static_cast<size_t>(INT_MAX) / s->height;
}

bool paint_valid(const FVM_BitmapPaint *p)
{
    if (!p)
    {
        return true;
    }
    if (!surface(p->source) || (p->repeat != 0 && p->repeat != 1) ||
        (p->smoothing != 0 && p->smoothing != 1))
    {
        return false;
    }
    for (unsigned int i = 0; i < 4; ++i)
    {
        if (!(std::fabs(p->multiply[i]) <= 65536 && std::fabs(p->add[i]) <= 65536))
        {
            return false;
        }
    }
    return true;
}

struct Box
{
    unsigned int left, top, right, bottom;
};


/* EN: Conservative clipped integer box. Narrow only after bounding.
 * RU: Консервативный отсечённый целый прямоугольник; сужать после ограничения. */
unsigned int clip(double x, unsigned int extent)
{
    return x <= 0 ? 0 : x >= extent ? extent : static_cast<unsigned int>(x);
}

Box box(const FVM_GraphicsMeshTriangle &triangle, const FVM_RasterSurface &dst)
{
    const FVM_GraphicsMeshVertex *v = triangle.vertices;
    double left = v[0].x, right = left, top = v[0].y, bottom = top;
    for (unsigned int i = 1; i < 3; ++i)
    {
        if (v[i].x < left)
        {
            left = v[i].x;
        }
        if (v[i].x > right)
        {
            right = v[i].x;
        }
        if (v[i].y < top)
        {
            top = v[i].y;
        }
        if (v[i].y > bottom)
        {
            bottom = v[i].y;
        }
    }
    Box result = {clip(std::floor(left), dst.width), clip(std::floor(top), dst.height),
        clip(std::ceil(right), dst.width), clip(std::ceil(bottom), dst.height)};
    return result;
}

#if defined(FVM_HAS_AGG) || defined(FVM_HAS_CAIRO)
/* EN: Positive clockwise edge test; include top and left edges only.
 * RU: Положительный обход; включать только верхнее и левое ребро. */
bool admit(const FVM_GraphicsMeshVertex &a, const FVM_GraphicsMeshVertex &b, double x, double y)
{
    const double dx = b.x - a.x, dy = b.y - a.y;
    const double cross = dx * (y - a.y) - dy * (x - a.x);
    return cross > 0 || (cross == 0 && (dy < 0 || (dy == 0 && dx > 0)));
}

bool inside(const FVM_GraphicsMeshTriangle &triangle, double x, double y)
{
    const FVM_GraphicsMeshVertex *v = triangle.vertices;
    const unsigned int a = triangle.area2 > 0 ? 1 : 2;
    const unsigned int b = triangle.area2 > 0 ? 2 : 1;
    return admit(v[0], v[a], x, y) && admit(v[a], v[b], x, y) && admit(v[b], v[0], x, y);
}
#endif
}


/* EN/RU: See graphics_mesh_internal.hpp. / См. graphics_mesh_internal.hpp. */
FVM_Result fvm_graphics_mesh_validate_style(const FVM_GraphicsMesh *mesh, const FVM_BitmapPaint *bitmap)
{
    if (!mesh || !paint_valid(bitmap))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (bitmap)
    {
        for (size_t i = 0; i < fvm_graphics_mesh_count(mesh); ++i)
        {
            FVM_GraphicsMeshTriangle triangle;
            if (fvm_graphics_mesh_get(mesh, i, &triangle) != FVM_OK || !triangle.uv_components)
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
    return FVM_OK;
}


/* EN/RU: See graphics_mesh.h. / См. graphics_mesh.h. */
extern "C" FVM_Result fvm_graphics_mesh_draw(const FVM_GraphicsMesh *mesh, FVM_RasterSurface *dst,
                                              FVM_RasterColor solid, const FVM_BitmapPaint *bitmap,
                                              unsigned long max_work)
try
{
    if (!surface(dst) || fvm_graphics_mesh_validate_style(mesh, bitmap) != FVM_OK ||
        !max_work || max_work > FVM_GRAPHICS_MESH_MAX_RASTER_WORK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const size_t count = fvm_graphics_mesh_count(mesh);
    unsigned long work = 0;
    for (size_t i = 0; i < count; ++i)
    {
        FVM_GraphicsMeshTriangle triangle;
        if (fvm_graphics_mesh_get(mesh, i, &triangle) != FVM_OK)
        {
            return FVM_INVALID_ARGUMENT;
        }
        const Box bounds = box(triangle, *dst);
        const unsigned long pixels = static_cast<unsigned long>(bounds.right - bounds.left) *
            (bounds.bottom - bounds.top);
        if (pixels > max_work - work)
        {
            return FVM_ERROR;
        }
        work += pixels;
    }
#if !defined(FVM_HAS_AGG) && !defined(FVM_HAS_CAIRO)
    (void)solid;
    return FVM_UNSUPPORTED;
#else
    if (!work)
    {
        return FVM_OK;
    }
    /* EN: Stage the whole active surface; source may alias the destination.
     * RU: Подготовить всю активную поверхность; источник может совпадать с dst. */
    const size_t stride = static_cast<size_t>(dst->width) * 4;
    fvm_detail::vector<unsigned char> staging(stride * dst->height);
    for (unsigned int y = 0; y < dst->height; ++y)
    {
        std::memcpy(staging.begin() + y * stride, dst->pixels + y * dst->stride, stride);
    }
    for (size_t i = 0; i < count; ++i)
    {
        FVM_GraphicsMeshTriangle triangle;
        FVM_Result result = fvm_graphics_mesh_get(mesh, i, &triangle);
        if (result != FVM_OK)
        {
            return result;
        }
        const Box bounds = box(triangle, *dst);
        for (unsigned int y = bounds.top; y < bounds.bottom; ++y)
        {
            for (unsigned int x = bounds.left; x < bounds.right; ++x)
            {
                if (!inside(triangle, x + 0.5, y + 0.5))
                {
                    continue;
                }
                unsigned char pixel[4] = {solid.r, solid.g, solid.b, solid.a};
                if (bitmap)
                {
                    FVM_GraphicsMeshSample sample;
                    result = fvm_graphics_mesh_sample(mesh, i, x + 0.5, y + 0.5, &sample);
                    if (result != FVM_OK || !sample.inside)
                    {
                        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
                    }
                    result = fvm_bitmap_sample_rgba(*bitmap, sample.u * bitmap->source->width,
                        sample.v * bitmap->source->height, pixel);
                    if (result != FVM_OK)
                    {
                        return result;
                    }
                }
                fvm_raster_over_pixel(staging.begin() + y * stride + x * 4, pixel);
            }
        }
    }
    /* EN: Publish active bytes only, preserving row padding.
     * RU: Публиковать только активные байты, оставляя padding строк. */
    for (unsigned int y = 0; y < dst->height; ++y)
    {
        std::memcpy(dst->pixels + y * dst->stride, staging.begin() + y * stride, stride);
    }
    return FVM_OK;
#endif
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
