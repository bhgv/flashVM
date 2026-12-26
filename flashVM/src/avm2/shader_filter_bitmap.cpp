/* Copyright (c) 2026 bhgv
 * [GC:] EN: Full-source ShaderFilter raster adapter; one sampled CPU plan.
 * RU: Растровый адаптер ShaderFilter целого источника; один план выборки CPU.
 */
#include "shader_filter_bitmap.hpp"
#include "shader_grid.hpp"
#include "activation.hpp"
#include "abc_ids.h"
#include "bitmap.hpp"
#include "host_bindings.hpp"
#include "library_values.hpp"
#include "loader_state.hpp"
#include "../standard/geometry_support.hpp"
#include "flashvm/pbj_rgba.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Reject fractional, nonfinite or unrepresentable signed offsets.
 * RU: Отклонить дробные, неконечные или непредставимые знаковые смещения. */
bool pixel_offset(double value, int32_t &out)
{
    if (!(value >= INT32_MIN && value <= INT32_MAX))
    {
        return false;
    }
    out = static_cast<int32_t>(value);
    return static_cast<double>(out) == value;
}


/* EN: Check complete live RGBA storage before borrowing it.
 * RU: Проверить целый живой буфер RGBA до заимствования. */
bool live(const FVM_BitmapState *bitmap)
{
    return bitmap && !bitmap->disposed && !bitmap->deferred && bitmap->width && bitmap->height &&
        bitmap->width <= FVM_BITMAP_MAX_EXTENT && bitmap->height <= FVM_BITMAP_MAX_EXTENT &&
        bitmap->pixels.size() == static_cast<size_t>(bitmap->width) * bitmap->height * 4U;
}


/* EN: Report only semantic errors; preserve engine work and resource results.
 * RU: Сообщить лишь семантические ошибки; сохранить результаты бюджета и ресурсов. */
FVM_Result invalid(FVM_Context *context, FVM_Result status)
{
    if (status == FVM_INVALID_ARGUMENT)
    {
        return raise_error(context, NativeArgumentError, "Invalid ShaderFilter input", 2004);
    }
    if (status == FVM_UNSUPPORTED)
    {
        return raise_error(context, NativeIllegalOperationError, "ShaderFilter outside finite CPU raster profile",
            FVM_AVM2_UNIMPLEMENTED_METHOD_ERROR);
    }
    return status;
}


/* EN: Convert clipped rows into a complete staged target; publish only once.
 * RU: Преобразовать обрезанные строки в целиком подготовленную цель;
 * опубликовать только один раз. */
FVM_Result publish(FVM_Object &target, FVM_BitmapState &bitmap, FVM_ExecutionWorkScope &work,
    const FVM_PbjFilterRegion &region, size_t grid_width, const fvm_detail::vector<float> &output,
    unsigned int channels)
{
    if (!region.width || !region.height)
    {
        return FVM_OK;
    }
    const size_t limit = byte_array_limit(target.owner);
    if (output.size() > limit / sizeof(float) ||
        bitmap.pixels.size() > limit - output.size() * sizeof(float))
    {
        return FVM_OUT_OF_MEMORY;
    }
    Bytes staged;
    FVM_Result status = resize_amf_bytes(work, staged, bitmap.pixels.size(), limit - output.size() * sizeof(float));
    if (status != FVM_OK)
    {
        return status;
    }
    std::memcpy(staged.begin(), bitmap.pixels.begin(), bitmap.pixels.size());
    const size_t row_cells = static_cast<size_t>(region.width) * channels;
    for (size_t y = 0; y < region.height; ++y)
    {
        const size_t source = ((region.source_y + y) * grid_width + region.source_x) * channels;
        const size_t dest = ((region.dest_y + y) * bitmap.width + region.dest_x) * 4U;
        status = fvm_pbj_float_rgba8(output.begin() + source, row_cells, region.width,
            channels, bitmap.transparent, staged.begin() + dest, region.width * 4U);
        if (status != FVM_OK)
        {
            return status;
        }
        for (size_t x = 0; x < region.width; ++x)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
            bitmap_flash_rgb(staged.begin() + dest + x * 4U);
        }
    }
    bitmap.pixels.swap(staged);
    return fvm_bitmap_publish_write(target);
}
}


/* EN/RU: See shader_filter_bitmap.hpp. / См. shader_filter_bitmap.hpp. */
FVM_Result apply_shader_filter(FVM_Object &target, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = target.owner;
    const char *const rect_names[] = {"x", "y", "width", "height"};
    const char *const point_names[] = {"x", "y"};
    double rect[4];
    double point[2];
    FVM_Result status = fvm_geometry_detail::numbers(context, args[1].object, rect_names, 4, rect);
    if (status == FVM_OK)
    {
        status = fvm_geometry_detail::numbers(context, args[2].object, point_names, 2, point);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_BitmapState *bitmap = fvm_bitmap_pixels(&target);
    const FVM_BitmapState *source = fvm_bitmap_pixels(args[0].object);
    if (!live(bitmap) || !live(source))
    {
        return raise_error(context, NativeArgumentError, "Invalid BitmapData", 2015);
    }
    FVM_PbjFilterExtensions ext;
    shader_filter_extensions(*args[3].object, ext);
    int32_t x = 0, y = 0;
    if (rect[0] != 0 || rect[1] != 0 || rect[2] != source->width || rect[3] != source->height ||
        ext.left || ext.top || ext.right || ext.bottom ||
        !pixel_offset(point[0], x) || !pixel_offset(point[1], y))
    {
        return invalid(context, FVM_UNSUPPORTED);
    }
    FVM_PbjFilterRegion region;
    status = fvm_pbj_filter_region(source->width, source->height, bitmap->width, bitmap->height, x, y, &region);
    if (status != FVM_OK)
    {
        return invalid(context, status);
    }
    FVM_ExecutionWorkScope work(context);
    ShaderGrid plan;
    status = plan.open(context, load_slot(args[3].object, LibraryFirst), work);
    if (status != FVM_OK)
    {
        return invalid(context, status);
    }
    if (plan.info().output_count < 3 || plan.info().output_count > 4)
    {
        return raise_error(context, NativeArgumentError, "Shader output incompatible with BitmapData", 2162);
    }
    FVM_PbjFloatGrid grid;
    grid.width = source->width;
    grid.height = source->height;
    grid.coordinate = FVM_PBJ_GRID_NO_COORDINATE;
    grid.origin_x = 0.5;
    grid.origin_y = 0.5;
    grid.step_x = 1.0;
    grid.step_y = 1.0;
    fvm_detail::vector<float> output;
    status = plan.run(work, grid, bitmap->pixels.size(), source, output);
    if (status == FVM_OK)
    {
        status = publish(target, *bitmap, work, region, grid.width, output,
            static_cast<unsigned int>(plan.info().output_count));
    }
    if (status == FVM_OK)
    {
        fvm_value_undefined(&out);
    }
    return invalid(context, status);
}
}
