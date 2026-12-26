/* Copyright (c) 2026 bhgv
 * EN: Build transparent preview tiles from detached solid drawing commands.
 * RU: Собирать прозрачные плитки предпросмотра из независимых сплошных контуров.
 */
#include "movie_preview_layers.hpp"


namespace
{


/* EN: Own the transient projected recording during creation of a new source tile.
 * RU: Владеть временной записью проекции при создании растра источника. */
struct PreviewBake
{
    FVM_MovieRaster *job; /* Owns only the projected paints. */

    /* EN: Start without a recording. / RU: Начать без записи. */
    PreviewBake() : job(0) {}
    /* EN: Free the transient recording. / RU: Освободить временную запись. */
    ~PreviewBake() { fvm_movie_raster_destroy(job); }
};


/* EN: Project each detached path once per bake, using the renderer's normal stroke metric.
 * RU: Проецировать контур только при растеризации, сохраняя штатную толщину обводки. */
FVM_Result preview_project(const FVM_MovieRaster &local, const FVM_Affine &basis, FVM_MovieRaster &projected)
{
    if (local.paints.empty())
    {
        return FVM_UNSUPPORTED;
    }
    const double scale = (basis.xx + std::sqrt(basis.xy * basis.xy + basis.yy * basis.yy)) * 0.5;
    for (size_t i = 0; i < local.paints.size(); ++i)
    {
        const Paint &paint = *local.paints[i];
        /* EN: A mesh outline alone cannot reproduce per-triangle paint.
         * RU: Один контур mesh не воспроизводит рисование треугольников. */
        if (paint.kind != Solid)
        {
            return FVM_UNSUPPORTED;
        }
        PaintPath path;
        FVM_Result result = fvm_path_create(&path.owned);
        if (result == FVM_OK)
        {
            result = fvm_path_append(path.owned, paint.path, &basis);
        }
        if (result == FVM_OK)
        {
            result = fvm_movie_raster_path(&projected, path.owned, paint.color, paint.width * scale,
                paint.even_odd, paint.antialias, paint.cap, paint.join, paint.miter_limit);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}
}


/* EN/RU: See movie_preview_layers.hpp. / См. movie_preview_layers.hpp. */
FVM_Result fvm_preview_layer_bake(const FVM_MovieRaster &local, const FVM_Affine &basis,
    size_t pixel_limit, RasterPlane &plane, int &left, int &top)
{
    const FVM_RasterColor transparent = {0, 0, 0, 0};
    PreviewBake projected;
    projected.job = fvm_movie_raster_create(1, 1, transparent);
    if (!projected.job)
    {
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result result = preview_project(local, basis, *projected.job);
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_PathBounds box = measure_paints(*projected.job).coverage;
    const double x = std::floor(box.x_min) - 2, y = std::floor(box.y_min) - 2;
    const double width = std::ceil(box.x_max) + 2 - x, height = std::ceil(box.y_max) + 2 - y;
    if (!(x > -1000000 && x < 1000000 && y > -1000000 && y < 1000000 &&
          width > 0 && width <= 4096 && height > 0 && height <= 4096 && width * height <= 1024U * 1024U &&
          width * height * 4 <= pixel_limit))
    {
        return FVM_UNSUPPORTED;
    }
    left = (int)x;
    top = (int)y;
    plane.allocate((unsigned)width, (unsigned)height);
    return replay(projected.job, &plane.surface, -left, -top, 0);
}
