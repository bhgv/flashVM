/* Copyright (c) 2026 bhgv
 * EN: Retain immutable local MovieClip images through composition-only updates.
 * RU: Удерживать локальные изображения MovieClip, когда меняется только композиция.
 */
#include "movie_layer_capture.hpp"
#include "movie_raster_plane.hpp"
#include <climits>
#include <cstring>
#include <new>

namespace
{


/* EN: Pair one host descriptor with its exact replay key and owned pixels.
 * RU: Хранить описание, точный ключ отрисовки и собственные пиксели слоя. */
struct Layer
{
    FVM_HostLayer image;                    /* Metadata and borrowed view of plane. */
    RasterPlane plane;                      /* Packed immutable pixels after capture. */
    fvm_detail::vector<unsigned char> key; /* Bounded, exact raster inputs. */
};


/* EN: One ordered frame; unused slots have no owned resources.
 * RU: Один кадр в порядке рисования. Пустые слоты не владеют ресурсами. */
struct LayerFrame
{
    Layer layers[FVM_HOST_LAYER_LIMIT]; /* Used entries appear in exact painter order. */
    unsigned count;                    /* Number of published entries. */
    unsigned long last_revision;       /* Last texture revision issued by this cache. */


    /* EN: Prepare empty storage. / RU: Подготовить пустое хранилище. */
    LayerFrame() : count(0), last_revision(0)
    {
    }
};


/* EN: Borrow the two distinct frames during a transactional update.
 * RU: Заимствовать два разных кадра на время обновления. */
struct LayerUpdate
{
    const LayerFrame *previous; /* Committed frame, nullable on first use. */
    LayerFrame *next;           /* Pending frame, discarded on any failure. */
};


/* EN: Realize one detached input, sharing the previous pixels when the key
 * matches. Only image changes allocate a texture revision. The caller owns job.
 * RU: Построить слой. При совпадении ключа разделить прошлые пиксели.
 * Ревизия текстуры меняется только с изображением. Запись принадлежит вызывающему. */
FVM_Result retain_layer(const FVM_MovieRaster &job, const FVM_HostLayer &pose, void *userdata)
{
    LayerUpdate &update = *static_cast<LayerUpdate *>(userdata);
    LayerFrame &frame = *update.next;
    Layer &layer = frame.layers[frame.count];
    FVM_Result result = fvm_movie_layer_key(job, layer.key);
    if (result != FVM_OK)
    {
        return result;
    }
    layer.image = pose;
    const Layer *old = update.previous && frame.count < update.previous->count ?
        &update.previous->layers[frame.count] : 0;
    if (old && old->key.size() == layer.key.size() &&
        !std::memcmp(old->key.begin(), layer.key.begin(), layer.key.size()))
    {
        layer.plane.retain(old->plane);
        layer.image.revision = old->image.revision;
    }
    else
    {
        if (frame.last_revision == ULONG_MAX)
        {
            return FVM_ERROR;
        }
        layer.plane.allocate(pose.width, pose.height);
        result = fvm_movie_raster_draw(&job, &layer.plane.surface);
        if (result != FVM_OK)
        {
            return result;
        }
        layer.image.revision = ++frame.last_revision;
    }
    layer.image.pixels = layer.plane.surface.pixels;
    layer.image.stride = layer.plane.surface.stride;
    ++frame.count;
    return FVM_OK;
}
}


/* EN: Owner-thread state of the frame cache. / RU: Состояние кэша в потоке владельца. */
struct FVM_HostLayers
{
    LayerFrame *frame; /* Sole owner of the last complete frame, or null. */
    bool updating;    /* Reject reentrant updates from getters. */
};


/* EN/RU: See host_layers.h. / См. host_layers.h. */
extern "C" FVM_Result fvm_host_layers_create(FVM_HostLayers **out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_HostLayers *layers = new (std::nothrow) FVM_HostLayers;
    if (!layers)
    {
        return FVM_OUT_OF_MEMORY;
    }
    layers->frame = 0;
    layers->updating = false;
    *out = layers;
    return FVM_OK;
}


/* EN/RU: See host_layers.h. / См. host_layers.h. */
extern "C" void fvm_host_layers_destroy(FVM_HostLayers *layers)
{
    if (layers)
    {
        delete layers->frame;
        delete layers;
    }
}


/* EN/RU: See host_layers.h. / См. host_layers.h. */
extern "C" FVM_Result fvm_host_layers_update(FVM_HostLayers *layers, FVM_Context *context, FVM_Object *root)
{
    if (!layers || layers->updating || !context || !root)
    {
        return FVM_INVALID_ARGUMENT;
    }
    LayerFrame *pending = new (std::nothrow) LayerFrame;
    if (!pending)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const LayerFrame *previous = layers->frame;
    pending->last_revision = previous ? previous->last_revision : 0;
    LayerUpdate update = {previous, pending};
    FVM_Result result;
    layers->updating = true;
    try
    {
        result = fvm_movie_layers_capture(context, root, retain_layer, &update);
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        result = FVM_ERROR;
    }
    layers->updating = false;
    if (result == FVM_OK)
    {
        layers->frame = pending;
        delete previous;
    }
    else
    {
        delete pending;
    }
    return result;
}


/* EN/RU: See host_layers.h. / См. host_layers.h. */
extern "C" FVM_Result fvm_host_layers_get(const FVM_HostLayers *layers, unsigned index, FVM_HostLayer *out)
{
    if (!layers || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!layers->frame || index >= layers->frame->count)
    {
        return FVM_NOT_FOUND;
    }
    *out = layers->frame->layers[index].image;
    return FVM_OK;
}
