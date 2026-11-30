/* Copyright (c) 2026 bhgv
 * EN: Cached detached thumbnails and vector viewports shared by raster jobs.
 * RU: Кэш независимых миниатюр и векторных областей для задач растера.
 */
#include "movie_raster.hpp"
#include "../../ports/channel_sync.h"
#include <new>
#include <vector>

struct FVM_DeferredRaster
{
    FVM_PortSync *sync; /* Guards reference counts and publication, outside raster work. */
    FVM_MovieRaster *commands; /* Native recording, exclusively borrowed by the first painter. */
    std::vector<unsigned char> pixels; /* Immutable after a successful rasterization. */
    unsigned refs, width, height;
    bool drawing;
    FVM_Result status;
};

/* EN: Adopt the recording after allocating the shared resource.
 * RU: Принять запись после создания общего ресурса. */
FVM_DeferredRaster *fvm_deferred_raster_create(FVM_MovieRaster *job, unsigned width, unsigned height)
{
    FVM_DeferredRaster *out = new (std::nothrow) FVM_DeferredRaster;
    if (!out)
    {
        return 0;
    }
    out->sync = fvm_port_sync_create();
    if (!out->sync)
    {
        delete out;
        return 0;
    }
    out->commands = job;
    out->refs = 1;
    out->width = width;
    out->height = height;
    out->drawing = false;
    out->status = FVM_NOT_FOUND;
    return out;
}

/* EN: Retain an already owned resource without waiting for rasterization.
 * RU: Удержать ресурс, не дожидаясь растеризации. */
void fvm_deferred_raster_retain(FVM_DeferredRaster *image)
{
    fvm_port_sync_lock(image->sync);
    ++image->refs;
    fvm_port_sync_unlock(image->sync);
}

/* EN: Release a retained image on either thread. / RU: Освободить ссылку в любом из потоков. */
void fvm_deferred_raster_release(FVM_DeferredRaster *image)
{
    if (image)
    {
        fvm_port_sync_lock(image->sync);
        const bool last = --image->refs == 0;
        fvm_port_sync_unlock(image->sync);
        if (last)
        {
            fvm_movie_raster_destroy(image->commands);
            fvm_port_sync_destroy(image->sync);
            delete image;
        }
    }
}

/* EN: Realize once and borrow the cached immutable pixels for this retained image.
 * RU: Растеризовать один раз и заимствовать неизменяемые пиксели удерживаемого изображения. */
FVM_Result fvm_deferred_raster_surface(FVM_DeferredRaster *image, FVM_RasterSurface *out)
{
    fvm_port_sync_lock(image->sync);
    while (image->drawing)
    {
        fvm_port_sync_wait(image->sync);
    }
    const size_t stride = (size_t)image->width * 4;
    if (image->commands)
    {
        FVM_MovieRaster *commands = image->commands;
        image->drawing = true;
        fvm_port_sync_unlock(image->sync);
        std::vector<unsigned char> pixels;
        FVM_Result result;
        try
        {
            pixels.resize(stride * image->height);
            FVM_RasterSurface target = {&pixels[0], image->width, image->height, stride};
            result = fvm_movie_raster_draw(commands, &target);
        }
        catch (const std::bad_alloc &)
        {
            result = FVM_OUT_OF_MEMORY;
        }
        fvm_movie_raster_destroy(commands);
        fvm_port_sync_lock(image->sync);
        image->commands = 0;
        image->drawing = false;
        image->status = result;
        image->pixels.swap(pixels);
        fvm_port_sync_signal_all(image->sync);
    }
    const FVM_Result result = image->status;
    if (result == FVM_OK)
    {
        FVM_RasterSurface source = {&image->pixels[0], image->width, image->height, stride};
        *out = source;
    }
    fvm_port_sync_unlock(image->sync);
    return result;
}
