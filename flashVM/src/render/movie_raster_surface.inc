/* Copyright (c) 2026 bhgv
 * EN: Draw an immutable recording into a borrowed destination surface.
 * RU: Рисовать неизменяемую запись в заимствованную поверхность.
 */


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
FVM_Result fvm_movie_raster_composite(const FVM_MovieRaster *job, FVM_RasterSurface *surface,
    FVM_RasterShaderPoll *poll)
{
    return replay(job, surface, 0, 0, 0, poll);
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
        clear(surface, job->background);
        return fvm_movie_raster_composite(job, surface);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See movie_raster.h. / См. movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_draw_shader_poll(const FVM_MovieRaster *job,
    FVM_RasterSurface *surface, size_t scratch_limit, FVM_PbjGridPoll callback, void *opaque)
{
    if (!job || !surface || !surface->pixels || !surface->width || !surface->height ||
        surface->width != job->width || surface->height != job->height ||
        surface->stride / 4U < surface->width ||
        surface->height > static_cast<size_t>(-1) / surface->stride)
    {
        return FVM_INVALID_ARGUMENT;
    }
    size_t budget = scratch_limit < max_layer_scratch_bytes ? scratch_limit : max_layer_scratch_bytes;
    if (surface->width > budget / 4U / surface->height)
    {
        return FVM_OUT_OF_MEMORY;
    }
    try
    {
        RasterPlane plane;
        plane.allocate(surface->width, surface->height);
        budget -= static_cast<size_t>(surface->width) * surface->height * 4U;
        clear(&plane.surface, job->background);
        FVM_RasterShaderPoll poll(callback, opaque);
        const FVM_Result result = replay(job, &plane.surface, 0, 0, &budget, callback ? &poll : 0);
        if (result == FVM_OK)
        {
            for (size_t row = 0; row < surface->height; ++row)
            {
                std::memcpy(surface->pixels + row * surface->stride,
                    plane.surface.pixels + row * plane.surface.stride, plane.surface.stride);
            }
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
