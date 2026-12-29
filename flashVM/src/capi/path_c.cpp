/* FlashVM: C embedding API: path.
 * File: src/capi/path_c.cpp.
 */

#include "flashvm/path.h"
#include "path_geometry_constants.h"
#include "path_internal.hpp"
#include "../render/quality_internal.hpp"
#include "../render/quality_constants.h"
#include "../render/curve_bounds.hpp"
#include "../details/vector.hpp"
#include <cmath>
#include <cstring>
#include <climits>
#include <new>

#ifdef FVM_HAS_AGG
#include "agg_path_storage.h"
#include "agg_conv_curve.h"
#include "agg_conv_stroke.h"
#include "agg_pixfmt_rgba.h"
#include "agg_renderer_scanline.h"
#include "agg_rasterizer_scanline_aa.h"
#include "agg_scanline_u.h"
#include "agg_gamma_functions.h"
#include "path_agg_caps.inc"

#elif defined(FVM_HAS_CAIRO)
#include "cairo.h"
#include "path_cairo_miter.inc"

#endif
/* Define FVM_Path struct and its representation. */
struct FVM_Path
{
    fvm_detail::vector<FVM_PathCommand> commands;
    bool open;


    /* Initialize Path and its owned state. */
    FVM_Path() : open(false)
    {
    }
};


/* Compute and return points. */
static unsigned int points(FVM_PathVerb v)
{
    return v == FVM_PATH_CLOSE ? 0 : v == FVM_PATH_CUBIC ? 3 : v == FVM_PATH_QUADRATIC ? 2 : 1;
}


/* Compute and return coordinate. */
static bool coordinate(double x)
{
    return x >= -FVM_PATH_GEOMETRY_MAX_COORDINATE && x <= FVM_PATH_GEOMETRY_MAX_COORDINATE;
}


/* Create path. */
extern "C" FVM_Result fvm_path_create(FVM_Path **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = new (std::nothrow) FVM_Path;
    return *out ? FVM_OK : FVM_OUT_OF_MEMORY;
}


/* Destroy path. */
extern "C" void fvm_path_destroy(FVM_Path *p)
{
    delete p;
}


/* Count path. */
extern "C" size_t fvm_path_count(const FVM_Path *p)
{
    return p ? p->commands.size() : 0;
}


/* Read path. */
extern "C" FVM_Result fvm_path_get(const FVM_Path *p, size_t i, FVM_PathCommand *out)
{
    if (!p || !out || i >= p->commands.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = p->commands[i];
    return FVM_OK;
}


/* Add path. */
extern "C" FVM_Result fvm_path_add(FVM_Path *p, const FVM_PathCommand *c)
{
    if (!p || !c || c->verb < FVM_PATH_MOVE || c->verb > FVM_PATH_CLOSE || (c->verb != FVM_PATH_MOVE && !p->open) ||
        p->commands.size() >= 1000000)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (unsigned int i = 0; i < points(c->verb); ++i)
    {
        if (!coordinate(c->x[i]) || !coordinate(c->y[i]))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    FVM_PathCommand copy;


    /* Computation / Вычисление и обновление состояния. */
    std::memset(&copy, 0, sizeof(copy));
    copy.verb = c->verb;
    for (unsigned int i = 0; i < points(c->verb); ++i)
    {
        copy.x[i] = c->x[i];
        copy.y[i] = c->y[i];
    }
    try
    {
        p->commands.push_back(copy);
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
    p->open = c->verb != FVM_PATH_CLOSE;
    return FVM_OK;
}


/* Update path point. */
extern "C" FVM_Result fvm_path_set_point(FVM_Path *p, size_t i, unsigned int n, double x, double y)
{
    if (!p || i >= p->commands.size() || n >= points(p->commands[i].verb) || !coordinate(x) || !coordinate(y))
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Computation / Вычисление и обновление состояния. */
    p->commands[i].x[n] = x;
    p->commands[i].y[n] = y;
    return FVM_OK;
}


/* EN/RU: See path_internal.hpp. / См. path_internal.hpp. */
bool fvm_path_transform_command(FVM_PathCommand &c, const FVM_Affine *m)
{
    if (!m)
    {
        return true;
    }
    for (unsigned int n = 0; n < points(c.verb); ++n)
    {
        double x = m->xx * c.x[n] + m->xy * c.y[n] + m->x0;
        double y = m->yx * c.x[n] + m->yy * c.y[n] + m->y0;
        if (!coordinate(x) || !coordinate(y))
        {
            return false;
        }
        c.x[n] = x;
        c.y[n] = y;
    }
    return true;
}


/* EN/RU: See path_internal.hpp. / См. path_internal.hpp. */
bool fvm_path_affine_valid(const FVM_Affine *m)
{
    return m && coordinate(m->xx) && coordinate(m->xy) && coordinate(m->yx) && coordinate(m->yy) && coordinate(m->x0) &&
           coordinate(m->y0);
}


/* Compute and return path transform. */
extern "C" FVM_Result fvm_path_transform(FVM_Path *p, const FVM_Affine *m)
{
    if (!p || !fvm_path_affine_valid(m))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        fvm_detail::vector<FVM_PathCommand> copy = p->commands;
        for (size_t i = 0; i < copy.size(); ++i)
        {
            if (!fvm_path_transform_command(copy[i], m))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
        p->commands.swap(copy);
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Append a borrowed source with optional borrowed affine transform to an exclusive destination.
 * Returns INVALID_ARGUMENT for bounds/transform errors and OUT_OF_MEMORY on reservation.
 * Supports source==destination; failure preserves commands/open state. No VM/GC/device callbacks. */
extern "C" FVM_Result fvm_path_append(FVM_Path *p, const FVM_Path *source, const FVM_Affine *m)
{
    if (!p || !source || (m && !fvm_path_affine_valid(m)) || p->commands.size() > FVM_PATH_GEOMETRY_MAX_COMMANDS ||
        source->commands.size() > FVM_PATH_GEOMETRY_MAX_COMMANDS - p->commands.size())
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        /* EN: Freeze the source length before reserving. Self-appends read only
         * the original prefix, including after relocation.
         * RU: Сохранить длину до выделения. При добавлении к себе читать только
         * исходное начало даже после перемещения памяти. */
        const size_t first = p->commands.size();
        const size_t count = source->commands.size();
        if (!count)
        {
            return FVM_OK;
        }
        const size_t total = first + count;
        size_t capacity = FVM_PATH_GEOMETRY_INITIAL_APPEND_CAPACITY;
        while (capacity < total)
        {
            capacity = capacity > FVM_PATH_GEOMETRY_MAX_COMMANDS / 2
                ? FVM_PATH_GEOMETRY_MAX_COMMANDS : capacity * 2;
        }
        p->commands.reserve(capacity);
        /* EN: Reserved POD writes cannot throw. Rewind just the appended tail
         * on a bad coordinate, leaving the previous contour state intact.
         * RU: Запись простых команд в резерв не бросает исключений. При неверной
         * координате удалить только новый хвост, сохранив состояние контура. */
        for (size_t i = 0; i < count; ++i)
        {
            FVM_PathCommand command = source->commands[i];
            if (m && !fvm_path_transform_command(command, m))
            {
                p->commands.resize(first);
                return FVM_INVALID_ARGUMENT;
            }
            p->commands.push_back(command);
        }
        p->open = source->open;
        return FVM_OK;
    }
    catch (...)
    {
        return FVM_OUT_OF_MEMORY;
    }
}

/* EN/RU: See path_internal.hpp. / См. path_internal.hpp. */
FVM_Result fvm_path_bounds_range(const FVM_Path &path, size_t begin, size_t end, FVM_PathBounds &out)
{
    if (begin > end || end > path.commands.size() ||
        (begin != end && path.commands[begin].verb != FVM_PATH_MOVE))
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    FVM_PathBounds box = {0, 0, 0, 0};
    double x = 0, y = 0, sx = 0, sy = 0;
    bool first = true;
    for (size_t i = begin; i < end; ++i)
    {
        const FVM_PathCommand &c = path.commands[i];
        if (c.verb == FVM_PATH_CLOSE)
        {
            x = sx;
            y = sy;
            continue;
        }
        unsigned int n = points(c.verb);
        if (first)
        {
            box.x_min = box.x_max = c.x[0];
            box.y_min = box.y_max = c.y[0];
            first = false;
        }
        if (c.verb == FVM_PATH_MOVE || c.verb == FVM_PATH_LINE)
        {
            fvm_geometry::extent(c.x[0], box.x_min, box.x_max);
            fvm_geometry::extent(c.y[0], box.y_min, box.y_max);
        }
        else
        {
            fvm_geometry::curve_bounds(x, c.x[0], c.x[1], c.x[2], n == 3, box.x_min, box.x_max);
            fvm_geometry::curve_bounds(y, c.y[0], c.y[1], c.y[2], n == 3, box.y_min, box.y_max);
        }
        x = c.x[n - 1];
        y = c.y[n - 1];
        if (c.verb == FVM_PATH_MOVE)
        {
            sx = x;
            sy = y;
        }
    }
    out = box;
    return FVM_OK;
}


/* Compute and return path bounds. */
extern "C" FVM_Result fvm_path_bounds(const FVM_Path *p, FVM_PathBounds *out)
{
    return p && out ? fvm_path_bounds_range(*p, 0, p->commands.size(), *out) : FVM_INVALID_ARGUMENT;
}


/* Compute and return valid surface. */
static bool valid_surface(const FVM_RasterSurface *s)
{
    return s && s->pixels && s->width && s->height && s->width <= 4096 && s->height <= 4096 &&
           s->stride >= (size_t)s->width * 4 && s->stride <= (size_t)INT_MAX / s->height;
}
#ifdef FVM_HAS_CAIRO


/* Compute and return packed pixel. */
static unsigned int packed_pixel(const unsigned char *p)
{
    unsigned int a = p[3];
    return (a << 24) | (((p[0] * a + 127) / 255) << 16) | (((p[1] * a + 127) / 255) << 8) | ((p[2] * a + 127) / 255);
}
#endif
/* Draw path. */
extern "C" FVM_Result
fvm_path_draw(const FVM_Path *p, FVM_RasterSurface *s, FVM_RasterColor color, double width, int even_odd)
{
    return fvm_path_draw_quality(p, s, color, width, even_odd, true);
}


/* Keep the coverage policy local to this draw, including strokes and masks. */
FVM_Result fvm_path_draw_quality(const FVM_Path *p,
                                 FVM_RasterSurface *s,
                                 FVM_RasterColor color,
                                 double width,
                                 int even_odd,
                                 bool antialias,
                                 FVM_StrokeCaps cap,
                                 unsigned join,
                                 double miter_limit)
{
    (void)antialias; /* NO_GRAPHICS validates inputs but has no backend policy to apply. */
    if (!p || !valid_surface(s) || !(width >= 0 && width <= 4096) || (even_odd != 0 && even_odd != 1) ||
        !cap.valid() || join > FVM_STROKE_JOIN_MITER ||
        !(miter_limit >= FVM_STROKE_MITER_MIN_LIMIT && miter_limit <= FVM_STROKE_MITER_MAX_LIMIT))
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < p->commands.size(); ++i)
    {
        for (unsigned int n = 0; n < points(p->commands[i].verb); ++n)
        {
            if (!(p->commands[i].x[n] >= -4096 && p->commands[i].x[n] <= 4096) ||
                !(p->commands[i].y[n] >= -4096 && p->commands[i].y[n] <= 4096))
            {
                return FVM_INVALID_ARGUMENT;
            }
        }
    }
#include "path_raster_backend.inc"
}


/* Compute and return path mask. */
extern "C" FVM_Result
fvm_path_mask(const FVM_Path *p, FVM_RasterSurface *dst, const FVM_RasterSurface *src, int even_odd)
{
    return fvm_path_mask_quality(p, dst, src, even_odd, true);
}


/* Mask sampling uses the same per-call edge policy as ordinary solid vector paths. */
FVM_Result fvm_path_mask_quality(
    const FVM_Path *p, FVM_RasterSurface *dst, const FVM_RasterSurface *src, int even_odd, bool antialias)
{
    return fvm_path_mask_width_quality(p, dst, src, 0, even_odd, antialias);
}


/* Prepare fill/stroke coverage completely before source-over composition touches pixels. */
FVM_Result fvm_path_mask_width_quality(const FVM_Path *p,
                                       FVM_RasterSurface *dst,
                                       const FVM_RasterSurface *src,
                                       double width,
                                       int even_odd,
                                       bool antialias,
                                       FVM_StrokeCaps cap,
                                       unsigned join,
                                       double miter_limit)
{
    if (!cap.valid() || join > FVM_STROKE_JOIN_MITER ||
        !(miter_limit >= FVM_STROKE_MITER_MIN_LIMIT && miter_limit <= FVM_STROKE_MITER_MAX_LIMIT) || !p || !(width >= 0 && width <= 4096) ||
        !valid_surface(dst) || !valid_surface(src) || src->width != dst->width || src->height != dst->height)
    {
        return FVM_INVALID_ARGUMENT;
    }

    /* Initialization / Инициализация локального состояния. */
    size_t size = (size_t)dst->width * dst->height * 4;
    unsigned char *mask = new (std::nothrow) unsigned char[size];
    if (!mask)
    {
        return FVM_OUT_OF_MEMORY;
    }
    std::memset(mask, 0, size);

    /* Initialization / Инициализация локального состояния. */
    FVM_RasterSurface s = {mask, dst->width, dst->height, (size_t)dst->width * 4};
    FVM_RasterColor white = {255, 255, 255, 255};
    FVM_Result result = fvm_path_draw_quality(p, &s, white, width, even_odd, antialias, cap, join, miter_limit);
    if (result == FVM_OK)
    {
        for (unsigned int y = 0; y < dst->height; ++y)
        {
            for (unsigned int x = 0; x < dst->width; ++x)
            {
                unsigned char *d = dst->pixels + y * dst->stride + x * 4;
                const unsigned char *v = src->pixels + y * src->stride + x * 4;
                unsigned int a = (v[3] * mask[((size_t)y * dst->width + x) * 4 + 3] + 127) / 255;
                if (!a)
                {
                    continue;
                }
                unsigned int alpha = a * 255 + d[3] * (255 - a);
                for (unsigned int c = 0; c < 3; ++c)
                {
                    d[c] = (unsigned char)((v[c] * a * 255 + d[c] * d[3] * (255 - a) + alpha / 2) / alpha);
                }
                d[3] = (unsigned char)((alpha + 127) / 255);
            }
        }
    }
    delete[] mask;
    return result;
}
