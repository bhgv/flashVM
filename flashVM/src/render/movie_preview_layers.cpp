/* Copyright (c) 2026 bhgv
 * EN: Keep movie preview artwork in transparent tiles as its transform changes.
 * RU: Сохранять изображение предпросмотра в прозрачных плитках при смене матрицы.
 */
#include "movie_preview_layers.hpp"
#include "movie_raster.hpp"
#include "movie_raster_plane.hpp"
#include "raster_blit.h"
#include "../details/vector.hpp"
#include "flashvm/affine.h"
#include <cmath>
#include <cstring>
#include <new>
#include <stdint.h>

namespace
{
const unsigned layer_limit = 64;              /* Artwork slots per preview. */
const unsigned mip_limit = 13;                /* Includes the original resolution. */
const size_t cache_bytes = 16U * 1024U * 1024U; /* Includes packed pixels and detached keys. */
const double settle_ms = 160;                 /* Stable stretch before an optional finer bake. */


/* EN: Own one local image, its exact shape key, and its stretch as observed on screen.
 * RU: Владеть одним локальным изображением, ключом контуров и наблюдаемым растяжением. */
struct Layer
{
    unsigned long id;                  /* Stable context-local identity, containing no VM pointer. */
    uint64_t generation;               /* Paint identity, retained across resolution changes. */
    uint64_t touched;                   /* Last presentation that used this entry. */
    fvm_detail::vector<unsigned char> key; /* Bounded immutable paint description. */
    RasterPlane images[mip_limit];     /* Transparent packed RGBA at decreasing resolutions. */
    unsigned count;                    /* Number of usable resolutions. */
    FVM_Affine baked;                  /* Rotation-free basis used when rasterizing. */
    FVM_Affine observed;               /* Latest rotation-free basis observed in playback. */
    double changed;                    /* Time of last scale or shear change. */
    int left, top;                     /* Pixel origin in the baked basis. */
    size_t bytes;                      /* Cache charge including mip levels and key. */

    /* EN: Prepare an unpopulated slot. / RU: Подготовить незаполненный слой. */
    Layer() : id(0), generation(0), touched(0), count(0), baked(), observed(), changed(0), left(0), top(0), bytes(0) {}
};


/* EN: Separate rotation and reflection from scale and shear using the column Gram matrix.
 * RU: Отделить поворот и отражение от масштаба и скоса через матрицу Грама столбцов. */
bool stretch(const FVM_Affine &world, FVM_Affine &basis)
{
    const double x = std::sqrt(world.xx * world.xx + world.yx * world.yx);
    if (!(x >= 1e-6 && x <= 4096))
    {
        return false;
    }
    const double shear = (world.xx * world.xy + world.yx * world.yy) / x;
    const double y = std::fabs(world.xx * world.yy - world.xy * world.yx) / x;
    if (!(y >= 1e-6 && y <= 4096 && std::fabs(shear) <= 4096))
    {
        return false;
    }
    const FVM_Affine value = {x, 0, shear, y, 0, 0};
    basis = value;
    return true;
}


/* EN: Ignore numerical noise from successive rotations when comparing two bases.
 * RU: Игнорировать вычислительный шум поворотов при сравнении двух базисов. */
bool near(double first, double second)
{
    return std::fabs(first - second) <= 1e-7 * (1 + std::fabs(first) + std::fabs(second));
}


/* EN: Check whether the image resolution and shear still match the desired basis.
 * RU: Проверить соответствие разрешения и скоса готового изображения текущему базису. */
bool same_stretch(const FVM_Affine &first, const FVM_Affine &second)
{
    return near(first.xx, second.xx) && near(first.xy, second.xy) && near(first.yy, second.yy);
}


/* EN: Form one two-by-two alpha-weighted mip pixel, with transparent padding outside the plane.
 * RU: Собрать пиксель мип-уровня из блока два на два по альфе, дополнив за границей прозрачностью. */
void average_pixel(const FVM_RasterSurface &src, unsigned x, unsigned y, unsigned char *dst)
{
    unsigned sum[3] = {0, 0, 0};
    unsigned alpha = 0;
    for (unsigned row = 2 * y; row < 2 * y + 2 && row < src.height; ++row)
    {
        for (unsigned col = 2 * x; col < 2 * x + 2 && col < src.width; ++col)
        {
            const unsigned char *pixel = src.pixels + row * src.stride + col * 4U;
            alpha += pixel[3];
            for (unsigned channel = 0; channel < 3; ++channel)
            {
                sum[channel] += pixel[channel] * pixel[3];
            }
        }
    }
    for (unsigned channel = 0; channel < 3; ++channel)
    {
        dst[channel] = alpha ? (unsigned char)((sum[channel] + alpha / 2) / alpha) : 0;
    }
    dst[3] = (unsigned char)((alpha + 2) / 4);
}


/* EN: Add smaller bitmap resolutions once per bake, while respecting available storage.
 * RU: Построить уменьшенные битмапы один раз при растеризации, соблюдая доступный бюджет. */
void mipmaps(Layer &layer, size_t limit)
{
    while (layer.count < mip_limit)
    {
        const FVM_RasterSurface &source = layer.images[layer.count - 1].surface;
        const unsigned width = (source.width + 1) / 2;
        const unsigned height = (source.height + 1) / 2;
        const size_t bytes = (size_t)width * height * 4U;
        if ((source.width == 1 && source.height == 1) || bytes > limit - layer.bytes)
        {
            break;
        }
        RasterPlane &image = layer.images[layer.count];
        image.allocate(width, height);
        for (unsigned y = 0; y < height; ++y)
        {
            for (unsigned x = 0; x < width; ++x)
            {
                average_pixel(source, x, y, image.surface.pixels + y * image.surface.stride + x * 4U);
            }
        }
        layer.bytes += bytes;
        ++layer.count;
    }
}


/* EN: Reproject an immutable tile and select a prefiltered bitmap when shrinking.
 * RU: Преобразовать готовую плитку и выбрать предварительно уменьшенный битмап при сжатии. */
FVM_Result compose(const Layer &layer, const FVM_Affine &world, FVM_RasterSurface &target)
{
    const FVM_Affine &basis = layer.baked;
    FVM_Affine pose;
    pose.xx = world.xx / basis.xx;
    pose.yx = world.yx / basis.xx;
    pose.xy = (world.xy - pose.xx * basis.xy) / basis.yy;
    pose.yy = (world.yy - pose.yx * basis.xy) / basis.yy;
    pose.x0 = world.x0 + pose.xx * layer.left + pose.xy * layer.top;
    pose.y0 = world.y0 + pose.yx * layer.left + pose.yy * layer.top;
    FVM_Affine inverse;
    if (fvm_affine_invert(&pose, &inverse) != FVM_OK)
    {
        return FVM_UNSUPPORTED;
    }
    const double x = std::sqrt(inverse.xx * inverse.xx + inverse.xy * inverse.xy);
    const double y = std::sqrt(inverse.yx * inverse.yx + inverse.yy * inverse.yy);
    double footprint = x > y ? x : y;
    unsigned level = 0;
    while (footprint >= 2 && level + 1 < layer.count)
    {
        footprint *= 0.5;
        pose.xx *= 2;
        pose.yx *= 2;
        pose.xy *= 2;
        pose.yy *= 2;
        ++level;
    }
    return fvm_raster_affine_over(target, layer.images[level].surface, pose);
}
}


/* EN: Retain a pose without retaining a tile from a previous frame.
 * RU: Сохранить позу без удержания плитки предыдущего кадра. */
struct PreviewPose
{
    unsigned long id;    /* Identity of the painted clip. */
    uint64_t generation; /* Identity of local artwork and color. */
    FVM_Affine world;    /* Copied authored matrix. */
    const Layer *tile;   /* Valid only for the current capture. */
};


/* EN: Owner-local storage. Nothing in this cache retains or refers to VM heap objects.
 * RU: Хранилище владельца. Кэш не хранит ссылок на объекты кучи VM. */
struct FVM_PreviewLayers
{
    Layer *layers[layer_limit]; /* Owned entries, nullable between frames. */
    size_t bytes, limit;        /* Current storage and its configured bound. */
    double now;                 /* Current monotonic time, in milliseconds. */
    uint64_t frame;             /* Presentation epoch for reclamation. */
    uint64_t paint_generation;  /* Allocates immutable artwork identities. */
    unsigned long bakes, reuses; /* Successful vector bakes and bitmap compositions from cache. */
    PreviewPose previous[layer_limit]; /* Previous authored painter order, poses only. */
    PreviewPose current[layer_limit];  /* Current painter order, including borrowed tiles. */
    unsigned prior_count, count;       /* Number of poses in each frame. */
    FVM_RasterColor background;         /* Exact fill of the last sealed frame. */
    bool complete;                     /* Every draw so far belongs to a retained tile. */
    bool sealed;                       /* The captured frame can seed a later transition. */
    bool moving;                       /* Intermediate composition is available. */
};


#include "movie_preview_motion.inc"


/* EN/RU: See movie_preview_layers.hpp. / См. movie_preview_layers.hpp. */
FVM_PreviewLayers *fvm_preview_layers_create(unsigned long memory_limit)
{
    FVM_PreviewLayers *cache = new (std::nothrow) FVM_PreviewLayers();
    if (cache)
    {
        cache->limit = memory_limit && memory_limit / 4 < cache_bytes ? memory_limit / 4 : cache_bytes;
    }
    return cache;
}


/* EN/RU: See movie_preview_layers.hpp. / См. movie_preview_layers.hpp. */
void fvm_preview_layers_destroy(FVM_PreviewLayers *cache)
{
    if (cache)
    {
        for (unsigned i = 0; i < layer_limit; ++i)
        {
            delete cache->layers[i];
        }
        delete cache;
    }
}


/* EN/RU: See movie_preview_layers.hpp. / См. movie_preview_layers.hpp. */
void fvm_preview_layers_begin(FVM_PreviewLayers &cache, double now)
{
    cache.prior_count = cache.sealed ? cache.count : 0;
    for (unsigned index = 0; index < cache.prior_count; ++index)
    {
        cache.previous[index] = cache.current[index];
        cache.previous[index].tile = 0;
    }
    cache.count = 0;
    cache.sealed = cache.moving = false;
    cache.complete = true;
    ++cache.frame;
    cache.now = now;
    for (unsigned index = 0; index < layer_limit; ++index)
    {
        Layer *entry = cache.layers[index];
        if (entry && cache.frame - entry->touched > 2)
        {
            cache.bytes -= entry->bytes;
            delete entry;
            cache.layers[index] = 0;
        }
    }
}


/* EN: Find an exact live identity or a reusable slot, preserving visible entries of the previous frame.
 * RU: Найти точный идентификатор или освободившееся место, сохраняя видимые слои прошлого кадра. */
static Layer **slot(FVM_PreviewLayers &cache, unsigned long id)
{
    Layer **vacant = 0;
    Layer **stale = 0;
    for (unsigned index = 0; index < layer_limit; ++index)
    {
        Layer **entry = &cache.layers[index];
        if (!*entry)
        {
            vacant = entry;
        }
        else if ((*entry)->id == id)
        {
            return entry;
        }
        else if (cache.frame - (*entry)->touched > 1 && (!stale || (*entry)->touched < (*stale)->touched))
        {
            stale = entry;
        }
    }
    return vacant ? vacant : stale;
}


/* EN: Keep the old image while stretch changes, and allow one new bake once it settles.
 * RU: Сохранять прежний растр при смене растяжения и разрешить одно обновление после паузы. */
static bool settled(Layer &layer, const FVM_Affine &basis, double now)
{
    if (!same_stretch(layer.observed, basis))
    {
        layer.observed = basis;
        layer.changed = now;
    }
    return !same_stretch(layer.baked, basis) && now - layer.changed >= settle_ms;
}


/* EN: Own the source recording only while the cache is building replacement pixels.
 * RU: Владеть исходной записью только во время подготовки новых пикселей. */
struct CaptureJob
{
    FVM_MovieRaster *raster; /* Owned temporary local paints. */

    /* EN: Prepare an empty transparent recording. / RU: Подготовить прозрачную запись. */
    CaptureJob() : raster(0)
    {
        const FVM_RasterColor transparent = {0, 0, 0, 0};
        raster = fvm_movie_raster_create(1, 1, transparent);
    }

    /* EN: Release the recording. / RU: Освободить запись. */
    ~CaptureJob()
    {
        fvm_movie_raster_destroy(raster);
    }
};


/* EN: Capture and rasterize a replacement within its storage budget.
 * RU: Захватить и растеризовать замену в пределах её бюджета памяти. */
static FVM_Result bake(Layer &layer, const FVM_Affine &basis, const void *key, size_t key_size,
    FVM_PreviewCapture capture, void *data, size_t limit)
{
    const size_t metadata = sizeof(Layer) + key_size;
    if (metadata >= limit)
    {
        return FVM_UNSUPPORTED;
    }
    CaptureJob local;
    if (!local.raster)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result result = capture(*local.raster, data);
    if (result == FVM_OK)
    {
        result = fvm_preview_layer_bake(*local.raster, basis, limit - metadata,
            layer.images[0], layer.left, layer.top);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_RasterSurface &image = layer.images[0].surface;
    layer.bytes = metadata + image.stride * image.height;
    layer.count = 1;
    layer.key.resize(key_size);
    std::memcpy(layer.key.begin(), key, key_size);
    layer.baked = layer.observed = basis;
    try
    {
        mipmaps(layer, limit);
    }
    catch (const std::bad_alloc &)
    {
        /* EN/RU: Keep the base tile. / Сохранить исходную плитку. */
    }
    return FVM_OK;
}


/* EN/RU: See movie_preview_layers.hpp. / См. movie_preview_layers.hpp. */
FVM_Result fvm_preview_layer_draw(FVM_PreviewLayers &cache, unsigned long id, const void *key, size_t key_size,
    FVM_PreviewCapture capture, void *data, const FVM_Affine &world, FVM_RasterSurface &target)
{
    FVM_Affine basis;
    Layer **entry = id ? slot(cache, id) : 0;
    if (!entry || !stretch(world, basis))
    {
        return FVM_UNSUPPORTED;
    }
    Layer *old = *entry;
    Layer *matching = 0;
    Layer *replacement = 0;
    FVM_Result result = FVM_UNSUPPORTED;
    try
    {
        if (old && old->id == id && old->key.size() == key_size &&
            std::memcmp(old->key.begin(), key, key_size) == 0)
        {
            matching = old;
            matching->touched = cache.frame;
            if (!settled(*matching, basis, cache.now))
            {
                const FVM_Result result = target.pixels ? compose(*matching, world, target) : FVM_OK;
                if (result == FVM_OK)
                {
                    ++cache.reuses;
                    remember_pose(cache, *matching, world);
                }
                return result;
            }
        }
        replacement = new Layer;
        const size_t used = cache.bytes - (old ? old->bytes : 0);
        result = bake(*replacement, basis, key, key_size, capture, data, cache.limit - used);
        if (result == FVM_OK)
        {
            replacement->id = id;
            replacement->generation = matching ? matching->generation : ++cache.paint_generation;
            replacement->touched = cache.frame;
            replacement->changed = cache.now;
            result = target.pixels ? compose(*replacement, world, target) : FVM_OK;
            if (result == FVM_OK)
            {
                *entry = replacement;
                cache.bytes = used + replacement->bytes;
                ++cache.bakes;
                remember_pose(cache, *replacement, world);
                delete old;
                return FVM_OK;
            }
        }
    }
    catch (const std::bad_alloc &)
    {
    }
    delete replacement;
    if (matching)
    {
        matching->changed = cache.now;
        const FVM_Result result = target.pixels ? compose(*matching, world, target) : FVM_OK;
        if (result == FVM_OK)
        {
            ++cache.reuses;
            remember_pose(cache, *matching, world);
        }
        return result;
    }
    return result == FVM_OUT_OF_MEMORY ? FVM_UNSUPPORTED : result;
}


/* EN/RU: See movie_preview_layers.hpp. / См. movie_preview_layers.hpp. */
void fvm_preview_layer_counts(const FVM_PreviewLayers &cache, unsigned long &bakes, unsigned long &reuses)
{
    bakes = cache.bakes;
    reuses = cache.reuses;
}
