/* Copyright (c) 2026 bhgv
 * EN: Validate a detached layer and build its exact local raster key.
 * RU: Проверить независимый слой и построить его точный локальный ключ.
 */
#include "movie_layer_capture.hpp"


/* EN/RU: See movie_layer_capture.hpp. / См. movie_layer_capture.hpp. */
FVM_Result fvm_movie_layer_key(const FVM_MovieRaster &job, fvm_detail::vector<unsigned char> &bytes)
{
    for (size_t i = 0; i < job.paints.size(); ++i)
    {
        if (job.paints[i]->group)
        {
            return FVM_UNSUPPORTED;
        }
    }
    const LayerBounds bounds = measure_paints(job);
    if (bounds.coverage.x_min < 0 || bounds.coverage.y_min < 0 ||
        bounds.coverage.x_max > job.width || bounds.coverage.y_max > job.height)
    {
        return FVM_UNSUPPORTED;
    }
    PaintKey key(bytes);
    key.scalar(job.width);
    key.scalar(job.height);
    return key_replay(key, job, 0, 0) ? FVM_OK : FVM_UNSUPPORTED;
}
