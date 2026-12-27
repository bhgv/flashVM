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


/* EN: Stage the complete frame for either public polling contract. job and
 * surface are borrowed, scratch_limit bounds private raster storage; poll
 * is optional and its first refusal is sticky throughout nested replay.
 * RU: Подготовить весь кадр для любого публичного контракта опроса. job и
 * surface заимствованы, scratch_limit ограничивает частный растр; poll
 * необязателен, первый отказ сохраняется во вложенном воспроизведении. */
static FVM_Result draw_shader_atomic(const FVM_MovieRaster *job,
    FVM_RasterSurface *surface, size_t scratch_limit, FVM_RasterShaderPoll *poll)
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
        const FVM_Result result = replay(job, &plane.surface, 0, 0, &budget, poll);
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


/* EN/RU: See public movie_raster.h. / См. публичный movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_draw_shader_poll(const FVM_MovieRaster *job,
    FVM_RasterSurface *surface, size_t scratch_limit, FVM_PbjGridPoll callback, void *opaque)
{
    FVM_RasterShaderPoll poll(callback, opaque);
    return draw_shader_atomic(job, surface, scratch_limit, callback ? &poll : 0);
}


/* EN/RU: See public movie_raster.h. / См. публичный movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_draw_shader_work_poll(const FVM_MovieRaster *job,
    FVM_RasterSurface *surface, size_t scratch_limit, FVM_PbjPreparePoll prepare,
    FVM_MovieRasterShaderSamplePoll sample, void *opaque)
{
    FVM_RasterShaderPoll poll(0, opaque);
    poll.prepare_callback = prepare;
    poll.sample_work = sample;
    return draw_shader_atomic(job, surface, scratch_limit, prepare || sample ? &poll : 0);
}
