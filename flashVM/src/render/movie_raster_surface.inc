/* Copyright (c) 2026 bhgv
 * EN: Draw an immutable recording into a borrowed destination surface.
 * RU: Рисовать неизменяемую запись в заимствованную поверхность.
 */


/* EN/RU: See movie_raster.hpp. / См. movie_raster.hpp. */
FVM_Result fvm_movie_raster_composite(const FVM_MovieRaster *job, FVM_RasterSurface *surface)
{
    return replay(job, surface, 0, 0, 0);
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
