/* Copyright (c) 2026 bhgv
 * EN: Store instance scaling grids and compute cropped render and inverse hit regions.
 * RU: Хранить сетки экземпляров, вычислять участки отрисовки и обратные координаты попадания.
 */
#include "movieclip_scale_grid.hpp"
#include "movieclip_state.hpp"
#include "movieclip_storage.hpp"
#include "../core/object_root_scope.hpp"
#include "../swf/format_constants.h"
#include "flashvm/standard.h"
#include <cfloat>
#include <cmath>

namespace
{


/* EN: Keep a split coordinate inside the actual natural bounds.
 * RU: Удержать границу участка внутри исходной рамки фигуры. */
double clamp(double value, double minimum, double maximum)
{
    return value < minimum ? minimum : value > maximum ? maximum : value;
}


/* EN: Preserve both margins when possible and collapse the center before shrinking the corners.
 * RU: По возможности сохранить края, сжимая их лишь после схлопывания центра. */
void split(double minimum, double maximum, double first, double last, double scale, FVM_ScaleGridAxis &axis)
{
    axis.source[0] = minimum;
    axis.source[1] = clamp(first, minimum, maximum);
    axis.source[2] = clamp(last, axis.source[1], maximum);
    axis.source[3] = maximum;
    const double left = axis.source[1] - minimum;
    const double right = maximum - axis.source[2];
    const double length = (maximum - minimum) * scale;
    const double margins = left + right;
    const double compression = margins > length ? length / margins : 1;
    axis.destination[0] = minimum * scale;
    axis.destination[3] = maximum * scale;
    axis.destination[1] = axis.destination[0] + left * compression;
    axis.destination[2] = axis.destination[3] - right * compression;
    if (axis.destination[2] < axis.destination[1])
    {
        axis.destination[2] = axis.destination[1];
    }
}


/* EN: Project and record the polygon of a slice in the ancestor's viewport.
 * RU: Спроецировать и записать многоугольник участка в системе предка. */
FVM_Result clip_slice(FVM_MovieRaster *recording, const FVM_Affine &basis,
    double left, double top, double right, double bottom, FVM_MovieRaster **out)
{
    FVM_Path *path = 0;
    FVM_Result result = fvm_path_create(&path);
    const double xs[] = {left, right, right, left, left};
    const double ys[] = {top, top, bottom, bottom, top};
    for (unsigned index = 0; result == FVM_OK && index < sizeof(xs) / sizeof(xs[0]); ++index)
    {
        FVM_PathCommand vertex = {};
        vertex.verb = !index ? FVM_PATH_MOVE : index == 4 ? FVM_PATH_CLOSE : FVM_PATH_LINE;
        vertex.x[0] = basis.xx * xs[index] + basis.xy * ys[index] + basis.x0;
        vertex.y[0] = basis.yx * xs[index] + basis.yy * ys[index] + basis.y0;
        result = fvm_path_add(path, &vertex);
    }
    FVM_PathBounds bounds;
    if (result == FVM_OK)
    {
        result = fvm_path_bounds(path, &bounds);
    }
    FVM_MovieRaster *mask = 0;
    if (result == FVM_OK)
    {
        result = fvm_movie_raster_mask(recording, &mask);
    }
    if (result == FVM_OK)
    {
        const FVM_RasterColor opaque = {255, 255, 255, 255};
        /* The shared interior edge belongs to one slice at each sample. */
        result = fvm_movie_raster_path(mask, path, opaque, 0, 0, false);
    }
    fvm_path_destroy(path);
    return result == FVM_OK ? fvm_movie_raster_masked_region(recording, mask, bounds, out) : result;
}
}


/* EN/RU: See movieclip_scale_grid.hpp. / См. movieclip_scale_grid.hpp. */
bool fvm_movie_scale_grid(const FVM_PathBounds &natural, const FVM_PathBounds &center,
    const FVM_Affine &local, const FVM_Affine &projected, FVM_MovieScaleGrid &grid)
{
    const double sx = std::sqrt(local.xx * local.xx + local.yx * local.yx);
    const double sy = std::sqrt(local.xy * local.xy + local.yy * local.yy);
    if (!(sx > 0 && sx <= DBL_MAX && sy > 0 && sy <= DBL_MAX) || (sx == 1 && sy == 1) ||
        natural.x_min >= natural.x_max || natural.y_min >= natural.y_max ||
        center.x_min >= center.x_max || center.y_min >= center.y_max)
    {
        return false;
    }
    split(natural.x_min, natural.x_max, center.x_min, center.x_max, sx, grid.x);
    split(natural.y_min, natural.y_max, center.y_min, center.y_max, sy, grid.y);
    grid.oriented = projected;
    grid.oriented.xx /= sx;
    grid.oriented.yx /= sx;
    grid.oriented.xy /= sy;
    grid.oriented.yy /= sy;
    return true;
}


/* EN/RU: See movieclip_scale_grid.hpp. / См. movieclip_scale_grid.hpp. */
FVM_Result fvm_movie_scale_slice(FVM_MovieRaster *recording, const FVM_MovieScaleGrid &grid,
    unsigned column, unsigned row, FVM_Affine &projection, FVM_MovieRaster **out)
{
    *out = 0;
    const FVM_ScaleGridAxis &x = grid.x;
    const FVM_ScaleGridAxis &y = grid.y;
    const double width = x.source[column + 1] - x.source[column];
    const double height = y.source[row + 1] - y.source[row];
    const double left = x.destination[column];
    const double right = x.destination[column + 1];
    const double top = y.destination[row];
    const double bottom = y.destination[row + 1];
    if (!(width > 0 && height > 0 && right > left && bottom > top))
    {
        return FVM_OK;
    }
    const FVM_Affine &basis = grid.oriented;
    const double sx = (right - left) / width;
    const double sy = (bottom - top) / height;
    const double dx = left - x.source[column] * sx;
    const double dy = top - y.source[row] * sy;
    projection.xx = basis.xx * sx;
    projection.yx = basis.yx * sx;
    projection.xy = basis.xy * sy;
    projection.yy = basis.yy * sy;
    projection.x0 = basis.xx * dx + basis.xy * dy + basis.x0;
    projection.y0 = basis.yx * dx + basis.yy * dy + basis.y0;
    return clip_slice(recording, basis, left, top, right, bottom, out);
}


/* EN/RU: See movieclip_scale_grid.hpp. / См. movieclip_scale_grid.hpp. */
double fvm_movie_scale_unproject(const FVM_ScaleGridAxis &axis, double coordinate)
{
    for (unsigned index = 0; index + 1 < FVM_SCALE_GRID_LINES; ++index)
    {
        const double left = axis.destination[index];
        const double right = axis.destination[index + 1];
        if (coordinate <= right && right > left)
        {
            return axis.source[index] + (coordinate - left) * (axis.source[index + 1] - axis.source[index]) /
                (right - left);
        }
    }
    /* Extrapolate beyond the last corner so the native shape cannot receive a false hit. */
    return axis.source[FVM_SCALE_GRID_LINES - 1] + coordinate - axis.destination[FVM_SCALE_GRID_LINES - 1];
}


namespace fvm_movieclip_scale_grid
{
using namespace fvm_movieclip_storage;
namespace
{
const char GridOverride[] = "scale_grid_override"; /* Private copy of the active instance rectangle. */


/* EN: Read obj's named coordinate as a finite Number, forwarding callback failures.
 * RU: Прочитать именованную координату obj как конечное число, передавая ошибки вызовов. */
FVM_Result coordinate(FVM_Context *context, FVM_Object *obj, const char *name, double &out)
{
    FVM_Value value;
    FVM_Result result = fvm_object_get(context, obj, name, &value);
    if (result == FVM_OK)
    {
        result = fvm_value_to_number(context, &value, &out);
    }
    return result != FVM_OK || std::fabs(out) <= DBL_MAX ? result : FVM_INVALID_ARGUMENT;
}
}


/* [GC:] EN/RU: See movieclip_scale_grid.hpp. / См. movieclip_scale_grid.hpp. */
FVM_Result scale_grid_rect(FVM_Context *context, FVM_Object *clip, FVM_Object *data,
    FVM_PathBounds &center, bool &present)
{
    present = false;
    const Properties::const_iterator override = data->properties.find(GridOverride);
    const Properties::const_iterator legacy = clip->properties.find("scale9Grid");
    if (override != data->properties.end() || legacy != clip->properties.end())
    {
        const FVM_Value &value = override != data->properties.end() ? override->second : legacy->second;
        if (value.type == FVM_VALUE_NULL || value.type == FVM_VALUE_UNDEFINED)
        {
            return FVM_OK;
        }
        if (value.type != FVM_VALUE_OBJECT || !value.object || value.object->owner != context)
        {
            return FVM_OK;
        }
        unsigned version = 0;
        FVM_Result result = fvm_movieclip_movie_version(context, clip, &version);
        if (result != FVM_OK || (version && version < FVM_SWF_VERSION_8))
        {
            return result;
        }
        FVM_Object *rectangle = value.object;
        double width = 0;
        double height = 0;
        result = coordinate(context, rectangle, "x", center.x_min);
        if (result == FVM_OK)
        {
            result = coordinate(context, rectangle, "y", center.y_min);
        }
        if (result == FVM_OK)
        {
            result = coordinate(context, rectangle, "width", width);
        }
        if (result == FVM_OK)
        {
            result = coordinate(context, rectangle, "height", height);
        }
        if (result != FVM_OK)
        {
            return result;
        }
        center.x_max = center.x_min + width;
        center.y_max = center.y_min + height;
        present = true;
        return FVM_OK;
    }
    FVM_Object *definition = 0;
    FVM_Object *grid = 0;
    if (private_object(data, "scene_symbol", definition) != FVM_OK ||
        private_object(definition, "scaling_grid", grid) != FVM_OK)
    {
        return FVM_OK;
    }
    if (!grid || grid->owner != context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const char *names[] = {"xMin", "yMin", "xMax", "yMax"};
    double *coordinates[] = {&center.x_min, &center.y_min, &center.x_max, &center.y_max};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
    {
        FVM_Value value;
        const FVM_Result result = field(grid, names[i], value);
        if (result != FVM_OK || value.type != FVM_VALUE_NUMBER || !(std::fabs(value.number) <= DBL_MAX))
        {
            return FVM_INVALID_ARGUMENT;
        }
        *coordinates[i] = value.number;
    }
    present = true;
    return FVM_OK;
}


/* [GC:] EN/RU: See movieclip_scale_grid.hpp. / См. movieclip_scale_grid.hpp. */
FVM_Result scale_grid_get(FVM_Context *context, FVM_Object *clip, unsigned int, const FVM_Value *, FVM_Value *out, void *)
{
    FVM_Object *data = 0;
    FVM_Result result = state(clip, data);
    FVM_PathBounds center;
    bool present = false;
    if (result == FVM_OK)
    {
        result = scale_grid_rect(context, clip, data, center, present);
    }
    if (result != FVM_OK || !present)
    {
        *out = object(0);
        return result;
    }
    const double coordinates[] = {center.x_min, center.y_min, center.x_max - center.x_min, center.y_max - center.y_min};
    FVM_Value args[4];
    for (size_t i = 0; i < sizeof(args) / sizeof(args[0]); ++i)
    {
        args[i] = number(coordinates[i]);
    }
    FVM_Object *rectangle = 0;
    result = fvm_construct(context, "flash.geom.Rectangle", 4, args, &rectangle);
    if (result == FVM_OK)
    {
        *out = object(rectangle);
    }
    return result;
}


/* [GC:] EN/RU: See movieclip_scale_grid.hpp. / См. movieclip_scale_grid.hpp. */
FVM_Result scale_grid_set(FVM_Context *context, FVM_Object *clip, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *)
{
    FVM_Object *data = 0;
    if (count != 1 || !args || state(clip, data) != FVM_OK ||
        (args->type != FVM_VALUE_NULL && args->type != FVM_VALUE_UNDEFINED &&
         (args->type != FVM_VALUE_OBJECT || !args->object || args->object->owner != context)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *rectangle = 0;
    if (args->type == FVM_VALUE_OBJECT)
    {
        const char *names[] = {"x", "y", "width", "height"};
        double coordinates[4];
        for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            const FVM_Result result = coordinate(context, args->object, names[i], coordinates[i]);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        FVM_Result result = fvm_object_create(context, &rectangle);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope retained(context, rectangle);
        for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            rectangle->properties[names[i]] = number(coordinates[i]);
        }
        data->properties[GridOverride] = object(rectangle);
    }
    else
    {
        data->properties[GridOverride] = object(0);
    }
    fvm_value_undefined(out);
    context->stage_update_pending = true;
    return FVM_OK;
}
}
