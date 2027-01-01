/* Copyright (c) 2027 bhgv
 * EN: Split at most one plain bitmap. Every other paint stays in its original order.
 * RU: Выделить не более одного обычного растра без перестановки остальных команд.
 */
#include "movie_raster_model.hpp"


/* [GC:] EN/RU: Contract/Договор — movie_raster_model.hpp. */
bool fvm_movie_raster_model(FVM_MovieRaster *job, FVM_Context *context, FVM_Object *object,
    const FVM_Path *path, const FVM_BitmapPaint &paint, const double *pose, int wire)
{
    FVM_ModelSplit *split = job && job->capture ? job->capture->model : 0;
    const FVM_Affine &m = paint.matrix;
    const unsigned w = paint.source->width, h = paint.source->height;
    if (!split || !split->stage || split->cut || job->isolated || paint.repeat ||
        m.xx != 1 || m.yy != 1 || m.xy || m.yx || !(m.x0 >= INT_MIN && m.x0 <= INT_MAX &&
        m.y0 >= INT_MIN && m.y0 <= INT_MAX) || m.x0 != (int)m.x0 || m.y0 != (int)m.y0 ||
        fvm_path_count(path) != 5)
    {
        return false;
    }
    for (unsigned i = 0; i < 5; ++i)
    {
        FVM_PathCommand item;
        if (fvm_path_get(path, i, &item) != FVM_OK ||
            item.verb != (i == 0 ? FVM_PATH_MOVE : FVM_PATH_LINE) ||
            (i == 4 && (item.x[0] != m.x0 || item.y[0] != m.y0)))
        {
            return false;
        }
        if (i < 4 && (item.x[0] != m.x0 + (i == 1 || i == 2 ? w : 0) ||
            item.y[0] != m.y0 + (i > 1 ? h : 0) || paint.multiply[i] != 1 || paint.add[i]))
        {
            return false;
        }
    }
    if (!split->stage(split->host, context, object, pose, wire, (int)m.x0, (int)m.y0, w, h))
    {
        return false;
    }
    split->cut = job->paints.size() + 1;
    return true;
}


/* EN/RU: Contract/Договор — movie_raster.h. */
extern "C" FVM_Result fvm_movie_raster_draw_split(const FVM_MovieRaster *job, size_t cut,
    FVM_RasterSurface *rear, FVM_RasterSurface *front)
{
    if (!job || !cut || cut - 1 > job->paints.size() || !rear || !front || !rear->pixels ||
        !front->pixels || rear->pixels == front->pixels || job->reused_panes ||
        rear->width != job->width || rear->height != job->height || front->width != job->width ||
        front->height != job->height || rear->stride < (size_t)job->width * 4 ||
        front->stride < (size_t)job->width * 4)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        const FVM_RasterColor transparent = {0, 0, 0, 0};
        clear(rear, job->background);
        clear(front, transparent);
        for (size_t i = 0; i < job->paints.size(); ++i)
        {
            const FVM_Result status = draw(*job->paints[i], i < cut - 1 ? rear : front);
            if (status != FVM_OK)
            {
                return status;
            }
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
