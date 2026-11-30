/* Copyright (c) 2026 bhgv
 * EN: Record and replay detached FlashVM paths, glyph contours and bitmap paints.
 * RU: Запись и растеризация независимых контуров FlashVM, текста и изображений.
 */
#include "movie_raster.hpp"
#include <cstring>
#include <new>
#include <vector>

namespace
{
const size_t max_recording_bytes = 96U * 1024U * 1024U; /* Bounds copied paints per frame. */
enum PaintKind { Solid, Bitmap, Gradient, Text };

struct Paint
{
    PaintKind kind;
    FVM_Path *path;
    FVM_DeferredRaster *deferred;
    FVM_RasterColor color;
    FVM_Affine matrix;
    FVM_TextFieldScrollInfo viewport;
    FVM_BitmapPaint bitmap;
    FVM_RasterSurface image;
    FVM_Gradient gradient;
    FVM_GradientStop stops[FVM_GRADIENT_MAX_STOPS];
    std::vector<unsigned char> pixels;
    double width, focal;
    int even_odd;
    bool antialias;
    unsigned cap, join, spread, interpolation;
    unsigned long memory_limit;

    /* EN: Initialize ownership before copying data. / RU: Подготовить владение перед копированием. */
    Paint() : path(0), deferred(0) {}
    /* EN: Retire the copied path. / RU: Освободить скопированный контур. */
    ~Paint() { fvm_deferred_raster_release(deferred); fvm_path_destroy(path); }
};
}

struct FVM_MovieRaster
{
    std::vector<Paint *> paints;
    FVM_RasterColor background;
    unsigned width, height;
    size_t bytes;

    /* EN: Release all admitted commands. / RU: Освободить принятые команды. */
    ~FVM_MovieRaster()
    {
        for (size_t i = 0; i < paints.size(); ++i)
        {
            delete paints[i];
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
    }
    return job;
}

/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" void fvm_movie_raster_destroy(FVM_MovieRaster *job) { delete job; }

/* EN: Admit and own a copied command, with room for its optional pixel source.
 * RU: Принять копию команды и учесть место для возможных исходных пикселей. */
static FVM_Result append(FVM_MovieRaster *job, const FVM_Path *path, size_t extra,
    PaintKind kind, double width, int even_odd, bool antialias, unsigned cap, unsigned join, Paint **out)
{
    const size_t points = fvm_path_count(path);
    if (points > max_recording_bytes / sizeof(FVM_PathCommand) || extra > max_recording_bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const size_t bytes = sizeof(Paint) + points * sizeof(FVM_PathCommand) + extra;
    if (bytes > max_recording_bytes - job->bytes)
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
    job->bytes += bytes;
    *out = paint;
    return FVM_OK;
}

/* EN: Copy solid paint and stroke selectors. / RU: Скопировать цвет и параметры обводки. */
FVM_Result fvm_movie_raster_path(FVM_MovieRaster *job, const FVM_Path *path, FVM_RasterColor color,
    double width, int rule, bool aa, unsigned cap, unsigned join)
{
    Paint *paint;
    FVM_Result result = append(job, path, 0, Solid, width, rule, aa, cap, join, &paint);
    if (result == FVM_OK)
    {
        paint->color = color;
    }
    return result;
}

/* EN: Keep a private copy of sampled source pixels. / RU: Сохранить отдельную копию исходных пикселей. */
FVM_Result fvm_movie_raster_bitmap(FVM_MovieRaster *job, const FVM_Path *path,
    const FVM_BitmapPaint *style, double width, int rule, bool aa, unsigned cap, unsigned join,
    FVM_DeferredRaster *deferred)
{
    Paint *paint;
    const FVM_RasterSurface &source = *style->source;
    const size_t stride = (size_t)source.width * 4;
    FVM_Result result = append(job, path, deferred ? 0 : stride * source.height, Bitmap, width, rule, aa, cap, join, &paint);
    if (result == FVM_OK)
    {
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

/* EN: Copy the style and stops while they are borrowed. / RU: Скопировать заимствованные параметры и цвета. */
FVM_Result fvm_movie_raster_gradient(FVM_MovieRaster *job, const FVM_Path *path,
    const FVM_Gradient *style, double width, int rule, unsigned spread, unsigned interpolation,
    double focal, bool aa, unsigned cap, unsigned join)
{
    Paint *paint;
    FVM_Result result = append(job, path, 0, Gradient, width, rule, aa, cap, join, &paint);
    if (result == FVM_OK)
    {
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
    const FVM_TextFieldScrollInfo &viewport, FVM_RasterColor color, bool aa, unsigned long limit)
{
    Paint *paint;
    FVM_Result result = append(job, path, 0, Text, 0, 0, aa, 0, 0, &paint);
    if (result == FVM_OK)
    {
        paint->matrix = matrix;
        paint->viewport = viewport;
        paint->color = color;
        paint->memory_limit = limit;
    }
    return result;
}

/* EN: Draw a single immutable command. / RU: Отрисовать одну неизменяемую команду. */
static FVM_Result draw(const Paint &p, FVM_RasterSurface *s)
{
    switch (p.kind)
    {
    case Solid:
        return fvm_path_draw_quality(p.path, s, p.color, p.width, p.even_odd, p.antialias, p.cap, p.join);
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
        return fvm_path_bitmap_paint_quality(p.path, s, &style, p.width, p.even_odd, p.antialias, p.cap, p.join);
    }
    case Gradient:
        return fvm_path_gradient_focal_quality(p.path, s, &p.gradient, p.width, p.even_odd, p.spread,
            p.interpolation, p.focal, p.antialias, p.cap, p.join);
    case Text:
        return fvm_paint_text_tile(p.antialias, p.memory_limit, p.path, p.matrix, p.viewport, p.color, s);
    }
    return FVM_ERROR;
}

/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_draw(const FVM_MovieRaster *job, FVM_RasterSurface *surface)
{
    if (!job || !surface || !surface->pixels || surface->width != job->width || surface->height != job->height ||
        surface->stride < (size_t)surface->width * 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        for (unsigned y = 0; y < surface->height; ++y)
        {
            unsigned char *pixel = surface->pixels + y * surface->stride;
            for (unsigned x = 0; x < surface->width; ++x, pixel += 4)
            {
                pixel[0] = job->background.r;
                pixel[1] = job->background.g;
                pixel[2] = job->background.b;
                pixel[3] = job->background.a;
            }
        }
        FVM_Result result = FVM_OK;
        for (size_t i = 0; result == FVM_OK && i < job->paints.size(); ++i)
        {
            result = draw(*job->paints[i], surface);
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
