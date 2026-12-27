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
#include "../core/numeric_words.hpp"
#include <cfloat>
#include "flashvm/pbj_rgba.h"
#include <cstring>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Use the existing AS3 truncated signed word for destination coordinates.
 * RU: Использовать существующее усечение до знакового слова AS3. */
int32_t pixel_offset(double value)
{
    return static_cast<int32_t>(fvm_numeric_signed_word(fvm_numeric_word(value)));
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
    const FVM_PbjFilterRegion &region, size_t grid_width, size_t grid_height,
    const fvm_detail::vector<float> &output,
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
    for (size_t y = 0; y < region.height; ++y)
    {
        for (size_t x = 0; x < region.width; ++x)
        {
            status = work.step();
            if (status != FVM_OK)
            {
                return status;
            }
        }
    }
    FVM_RasterSurface surface = {staged.begin(), bitmap.width, bitmap.height,
        static_cast<size_t>(bitmap.width) * 4U};
    status = fvm_pbj_float_rgba8_region(output.begin(), output.size(), grid_width,
        grid_height, channels, bitmap.transparent, &region,
        &surface, staged.size());
    if (status != FVM_OK)
    {
        return status;
    }
    for (size_t y = 0; y < region.height; ++y)
    {
        const size_t dest = ((region.dest_y + y) * bitmap.width + region.dest_x) * 4U;
        for (size_t x = 0; x < region.width; ++x)
        {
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
    if (rect[0] != 0 || rect[1] != 0 || !(rect[2] >= -DBL_MAX && rect[2] <= DBL_MAX) ||
        !(rect[3] >= -DBL_MAX && rect[3] <= DBL_MAX))
    {
        return invalid(context, FVM_UNSUPPORTED);
    }
    FVM_PbjFilterGrid geometry;
    status = fvm_pbj_filter_extended_grid(source->width, source->height, &ext,
        bitmap->width, bitmap->height, pixel_offset(point[0]), pixel_offset(point[1]), &geometry);
    if (status != FVM_OK)
    {
        return invalid(context, status);
    }
    FVM_ExecutionWorkScope work(context);
    ShaderGrid plan;
    status = plan.open(context, load_slot(args[3].object, LibrarySixth), work);
    if (status != FVM_OK)
    {
        return invalid(context, status);
    }
    if (plan.info().output_count < 3 || plan.info().output_count > 4)
    {
        return raise_error(context, NativeArgumentError, "Shader output incompatible with BitmapData", 2162);
    }
    /* EN: No positive output area; the program was admitted, but there are
     * no texture samples to prepare and no destination bytes to publish.
     * RU: Нет положительной области выхода; программа допущена, но нет
     * отсчётов для подготовки текстур и байтов назначения для публикации. */
    if (!geometry.width || !geometry.height)
    {
        fvm_value_undefined(&out);
        return FVM_OK;
    }
    FVM_PbjFloatGrid grid;
    grid.width = geometry.width;
    grid.height = geometry.height;
    grid.coordinate = FVM_PBJ_GRID_NO_COORDINATE;
    grid.origin_x = geometry.origin_x;
    grid.origin_y = geometry.origin_y;
    grid.step_x = 1.0;
    grid.step_y = 1.0;
    fvm_detail::vector<float> output;
    status = plan.run(work, grid, bitmap->pixels.size(), source, output);
    if (status == FVM_OK)
    {
        status = publish(target, *bitmap, work, geometry.clip, grid.width, grid.height, output,
            static_cast<unsigned int>(plan.info().output_count));
    }
    if (status == FVM_OK)
    {
        fvm_value_undefined(&out);
    }
    return invalid(context, status);
}
}
