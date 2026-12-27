/* Copyright (c) 2026 bhgv
 * [GC:] EN: Evaluate a sampled Shader tile before existing native path composition.
 * RU: Вычислить тайл Shader до общей нативной композиции контура.
 */
#include "shader_paint.hpp"
#include "movieclip_storage.hpp"
#include "../avm2/shader_grid.hpp"
#include "../avm2/loader_state.hpp"
#include "../core/execution_work_scope.hpp"
#include "../render/quality_internal.hpp"
#include "../render/raster_blit.h"
#include "../capi/projective_paint_internal.hpp"
#include "flashvm/affine.h"
#include "flashvm/pbj_rgba.h"
#include <cmath>
#include <new>


namespace
{
using namespace fvm_movieclip_storage;


/* EN: Read private coefficients and compose shader→local→device.
 * RU: Прочитать закрытые коэффициенты и составить шейдер→клип→экран. */
FVM_Result transform(FVM_Object &record, const FVM_Affine &world, FVM_Affine &out)
{
    FVM_Affine local;
    double *cells[] = {&local.xx, &local.xy, &local.yx, &local.yy, &local.x0, &local.y0};
    const char *names[] = {"xx", "xy", "yx", "yy", "x0", "y0"};
    for (unsigned i = 0; i < 6; ++i)
    {
        FVM_Value value;
        if (field(&record, names[i], value) != FVM_OK || value.type != FVM_VALUE_NUMBER ||
            !(value.number >= -1000000 && value.number <= 1000000))
        {
            return FVM_INVALID_ARGUMENT;
        }
        *cells[i] = value.number;
    }
    out.xx = world.xx * local.xx + world.xy * local.yx;
    out.xy = world.xx * local.xy + world.xy * local.yy;
    out.yx = world.yx * local.xx + world.yy * local.yx;
    out.yy = world.yx * local.xy + world.yy * local.yy;
    out.x0 = world.xx * local.x0 + world.xy * local.y0 + world.x0;
    out.y0 = world.yx * local.x0 + world.yy * local.y0 + world.y0;
    return FVM_OK;
}


/* EN: Numeric mapping of a tile's absolute device pixel centers through
 * the projected clip plane and the inverse shader matrix.
 * RU: Численное отображение центров пикселей тайла через плоскость
 * проецируемого клипа и обратную матрицу шейдера. */
struct ProjectiveCoordinates
{
    const FVM_ProjectivePaintMap *plane; /* EN: Borrowed validated map. / RU: Заимствованная карта. */
    FVM_Affine inverse;                   /* EN: Clip to shader. / RU: Клип в шейдер. */
    unsigned int x;                       /* EN: Tile origin X. / RU: Начало X. */
    unsigned int y;                       /* EN: Tile origin Y. / RU: Начало Y. */
};


/* EN: Invert device pixel center (column,row); hidden plane returns NOT_FOUND.
 * RU: Обратить центр пикселя (столбец,строка); скрытая плоскость — NOT_FOUND. */
FVM_Result map_sample(void *opaque, size_t column, size_t row, double *out_x, double *out_y)
{
    const ProjectiveCoordinates &map = *static_cast<ProjectiveCoordinates *>(opaque);
    double x, y;
    if (!fvm_projective_paint_local(*map.plane, map.x + column + 0.5,
        map.y + row + 0.5, x, y))
    {
        return FVM_NOT_FOUND;
    }
    *out_x = map.inverse.xx * x + map.inverse.xy * y + map.inverse.x0;
    *out_y = map.inverse.yx * x + map.inverse.yy * y + map.inverse.y0;
    return FVM_OK;
}


/* EN: Apply the existing bitmap color conversion to visible samples only.
 * Hidden plane samples must stay transparent even with alpha offsets; the
 * final path's sampled style therefore uses identity color coefficients.
 * RU: Применить имеющееся преобразование цвета только к видимым отсчётам.
 * Скрытые отсчёты прозрачны даже при смещении альфы; итоговый стиль контура
 * использует единичные коэффициенты цвета. */
FVM_Result projective_color(FVM_ExecutionWorkScope &work, FVM_BitmapPaint &paint,
    const fvm_detail::vector<unsigned char> &valid, FVM_RasterSurface &image)
{
    for (unsigned int k = 0; k < 4; ++k)
    {
        if (!(std::fabs(paint.multiply[k]) <= 65536 && std::fabs(paint.add[k]) <= 65536))
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    for (unsigned int row = 0; row < image.height; ++row)
    {
        for (unsigned int column = 0; column < image.width; ++column)
        {
            FVM_Result status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            const size_t index = static_cast<size_t>(row) * image.width + column;
            unsigned char *pixel = image.pixels + index * 4U;
            if (valid[index])
            {
                status = fvm_bitmap_sample_rgba(paint, column + 0.5, row + 0.5, pixel);
                if (status != FVM_OK)
                {
                    return status;
                }
            }
            else
            {
                pixel[0] = pixel[1] = pixel[2] = pixel[3] = 0;
            }
        }
    }
    for (unsigned int k = 0; k < 4; ++k)
    {
        paint.multiply[k] = 1;
        paint.add[k] = 0;
    }
    return FVM_OK;
}


/* EN: Clip a finite bound to a pixel edge before converting to an integer.
 * RU: Отсечь конечную границу по пикселям перед приведением к целому. */
unsigned int edge(double value, unsigned int limit)
{
    return value <= 0 ? 0 : value >= limit ? limit : static_cast<unsigned int>(value);
}


/* EN: Select a clipped fill tile with one-pixel coverage padding. Positive
 * stroke widths use the whole destination (covers cap/join extensions).
 * RU: Выбрать отсечённый тайл заливки с запасом покрытия в пиксель.
 * Положительная толщина линии использует всю цель с учётом торцов/стыков. */
FVM_Result tile(const FVM_Path *path, double stroke_width, unsigned int width,
    unsigned int height, unsigned int &x, unsigned int &y,
    unsigned int &tile_width, unsigned int &tile_height)
{
    x = y = 0;
    tile_width = width;
    tile_height = height;
    if (stroke_width > 0)
    {
        return FVM_OK;
    }
    if (!fvm_path_count(path))
    {
        tile_width = tile_height = 0;
        return FVM_OK;
    }
    FVM_PathBounds bounds;
    const FVM_Result status = fvm_path_bounds(path, &bounds);
    if (status != FVM_OK)
    {
        return status;
    }
    x = edge(std::floor(bounds.x_min - 1), width);
    y = edge(std::floor(bounds.y_min - 1), height);
    const unsigned int right = edge(std::ceil(bounds.x_max + 1), width);
    const unsigned int bottom = edge(std::ceil(bounds.y_max + 1), height);
    tile_width = right > x ? right - x : 0;
    tile_height = bottom > y ? bottom - y : 0;
    return FVM_OK;
}
}


/* EN/RU: See shader_paint.hpp. / См. shader_paint.hpp. */
FVM_Result fvm_movieclip_shader_draw(FVM_Context *context, FVM_Object &record,
    const FVM_Affine &world, const FVM_Path *path, FVM_RasterSurface *destination,
    const double *multiply, const double *add, int even_odd, double stroke_width,
    FVM_StrokeCaps cap, unsigned join, FVM_MovieRaster *recording, double miter_limit,
    const FVM_ProjectivePaintMap *projection)
try
{
    using namespace fvm_avm2;
    unsigned int width = 0, height = 0;
    if (!fvm_movie_raster_extent(recording, width, height))
    {
        if (!destination)
        {
            return FVM_INVALID_ARGUMENT;
        }
        width = destination->width;
        height = destination->height;
    }
    if (!width || !height || width > 4096 || height > 4096 || !path ||
        (projection && (stroke_width != 0 || !fvm_projective_paint_map_valid(*projection))))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned int x = 0, y = 0, tw = 0, th = 0;
    FVM_Result status = tile(path, stroke_width, width, height, x, y, tw, th);
    if (status != FVM_OK || !tw || !th)
    {
        return status;
    }
    FVM_Affine device;
    status = transform(record, world, device);
    FVM_PbjFloatGrid grid = {tw, th, FVM_PBJ_GRID_NO_COORDINATE, 0, 0, 0, 0};
    ProjectiveCoordinates map;
    map.plane = projection;
    map.x = x;
    map.y = y;
    double x_per_row = 0, y_per_column = 0;
    if (status == FVM_OK)
    {
        status = fvm_affine_inverse_point(&device, FVM_AFFINE_POINT,
            projection ? 0 : x + 0.5, projection ? 0 : y + 0.5,
            &grid.origin_x, &grid.origin_y);
    }
    if (status == FVM_OK)
    {
        status = fvm_affine_inverse_point(&device, FVM_AFFINE_VECTOR,
            1, 0, &grid.step_x, &y_per_column);
    }
    if (status == FVM_OK)
    {
        status = fvm_affine_inverse_point(&device, FVM_AFFINE_VECTOR,
            0, 1, &x_per_row, &grid.step_y);
    }
    if (projection && status == FVM_OK)
    {
        const FVM_Affine inverse = {grid.step_x, y_per_column, x_per_row, grid.step_y,
            grid.origin_x, grid.origin_y};
        map.inverse = inverse;
    }
    FVM_Value shader;
    if (status == FVM_OK)
    {
        status = field(&record, "shader", shader);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ExecutionWorkScope work(context);
    ShaderGrid loader;
    status = loader.open(context, shader, work);
    if (status != FVM_OK)
    {
        return status;
    }
    const size_t channels = loader.info().output_count;
    if (channels != 3 && channels != 4)
    {
        return FVM_UNSUPPORTED;
    }
    const size_t pixels = static_cast<size_t>(tw) * th;
    const size_t bytes = pixels * 4U;
    fvm_detail::vector<float> output;
    /* EN: Count both the RGBA tile and the recorder's private copy, if any.
     * RU: Учесть RGBA-тайл и собственную копию записи при её наличии. */
    const size_t target_bytes = recording ? bytes * 2U : bytes;
    fvm_detail::vector<unsigned char> valid;
    if (projection)
    {
        ShaderGridExecution execution;
        status = loader.prepare(work, grid, target_bytes + pixels, 0, execution);
        if (status == FVM_OK)
        {
            status = charge_byte_array(work, pixels);
        }
        if (status == FVM_OK)
        {
            valid.resize(pixels);
            while (status == FVM_OK && execution.remaining())
            {
                status = execution.advance_mapped(work, 64, map_sample, &map, valid.begin(), valid.size());
            }
        }
        if (status == FVM_OK)
        {
            status = execution.take(output);
        }
    }
    else
    {
        status = loader.run(work, grid, target_bytes, 0, output, x_per_row, y_per_column);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    status = charge_byte_array(work, target_bytes);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_detail::vector<unsigned char> rgba(bytes);
    status = fvm_pbj_float_rgba8(output.begin(), output.size(), pixels,
        static_cast<unsigned int>(channels), 1, rgba.begin(), rgba.size());
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_RasterSurface image = {rgba.begin(), tw, th, static_cast<size_t>(tw) * 4U};
    FVM_BitmapPaint paint;
    fvm_bitmap_paint_init(&paint);
    paint.source = &image;
    paint.matrix.x0 = x;
    paint.matrix.y0 = y;
    paint.repeat = 0;
    paint.smoothing = 0;
    for (unsigned i = 0; i < 4; ++i)
    {
        paint.multiply[i] = multiply[i];
        paint.add[i] = add[i];
    }
    if (projection)
    {
        status = projective_color(work, paint, valid, image);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    const bool aa = context->stage_quality != FVM_STAGE_QUALITY_LOW;
    /* EN: No Shader VM object is retained by the detached raster command.
     * RU: Независимая растровая команда не хранит Shader-объект VM. */
    if (recording)
    {
        return fvm_movie_raster_bitmap(recording, path, &paint, stroke_width,
            even_odd, aa, cap, join, 0, miter_limit, 0);
    }
    return fvm_path_bitmap_paint_quality(path, destination, &paint, stroke_width,
        even_odd, aa, cap, join, miter_limit);
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
