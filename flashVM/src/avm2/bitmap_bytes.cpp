/* Copyright (c) 2026 bhgv
 * [GC:] EN: Copy clipped ARGB rows between BitmapData and owner-local ByteArray buffers.
 * RU: Копировать обрезанные строки ARGB между BitmapData и локальными буферами ByteArray.
 */
#include "bitmap.hpp"
#include "bitmap_argb.hpp"
#include "activation.hpp"
#include "byte_array.hpp"
#include "byte_array_shared.hpp"
#include "byte_array_ids.h"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/bitmap_region.hpp"
#include "../standard/bitmap_transfer.hpp"
#include "../core/execution_work_scope.hpp"
#include "flashvm/stage.h"
#include <algorithm>
#include <cmath>

namespace fvm_avm2
{
namespace
{
const size_t PixelSize = sizeof(uint32_t); /* Bytes per native RGBA pixel and exported ARGB word. */

/* EN: Round a pixel boundary to the nearest integer, using the even value at a tie.
 * RU: Округлить границу до ближайшего целого, выбирая чётное при половине. */
double pixel_boundary(double value)
{
    const double lower = std::floor(value);
    const double fraction = value - lower;
    return lower + (fraction > 0.5 || (fraction == 0.5 && std::fmod(lower, 2.0) != 0.0) ? 1.0 : 0.0);
}


/* [GC:] EN: Read both bounds of rectangle, round each and find the part inside bitmap.
 * RU: Прочитать и округлить обе границы rectangle, затем обрезать по bitmap. */
FVM_Result clip_pixel_rectangle(FVM_Object &bitmap, FVM_Object &rectangle,
                                FVM_BitmapRegion &region, FVM_BitmapState *&pixels)
{
    const char *const fields[] = {"x", "y", "width", "height"};
    const FVM_Result result = fvm_geometry_detail::numbers(bitmap.owner, &rectangle, fields, 4, region.box);
    if (result != FVM_OK)
    {
        return result;
    }
    pixels = fvm_bitmap_pixels(&bitmap);
    if (!pixels || pixels->disposed)
    {
        return FVM_INVALID_ARGUMENT;
    }
    bitmap_pixel_bounds(region,*pixels);
    return FVM_OK;
}


/* [GC:] EN: Export region from bitmap to a new buffer in script. On success
 * out receives the buffer with position past the last ARGB word.
 * RU: Выдать region из bitmap новым буфером в script. При успехе out получает
 * буфер с позицией после последнего слова ARGB. */
FVM_Result read_pixels(Script &script, const FVM_BitmapState &bitmap, const FVM_BitmapRegion &region, FVM_Value &out)
{
    FVM_Value value;
    FVM_Result result = new_byte_array(script, value);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(script.context, value.object);
    ByteArray &bytes = *byte_array(script.context, value);
    const size_t size = static_cast<size_t>(region.width) * region.height * PixelSize;
    result = resize_byte_array(script, bytes.data, size);
    if (result != FVM_OK)
    {
        return result;
    }
    bitmap_export_argb(bitmap,region,bytes.data.begin(),bytes.little);
    bytes.position = size;
    out = value;
    return FVM_OK;
}


/* [GC:] EN: Write region of bitmap from complete words at the cursor in bytes.
 * Charge script before writing. A short buffer commits its available prefix and
 * raises EOFError. A completed transfer returns undefined in out.
 * RU: Записать region в bitmap полными словами от курсора bytes. Учесть работу
 * в script до записи. Короткий буфер записывает доступные пиксели и вызывает
 * EOFError. При завершении вернуть undefined в out. */
FVM_Result write_pixels(Script &script, FVM_Object &target, FVM_BitmapState &bitmap, const FVM_BitmapRegion &region,
                         ByteArray &bytes, FVM_Value &out)
{
    const size_t area = static_cast<size_t>(region.width) * region.height;
    size_t count;
    FVM_Result result;
    {
        ByteArrayReadAccess access(bytes);
        count = std::min(area, access.available() / PixelSize);
        result = charge_byte_array(script, count * PixelSize);
        if (result != FVM_OK)
        {
            return result;
        }
        if (count)
        {
            bitmap_import_argb(bitmap,region,access.data().begin()+bytes.position,count,bytes.little);
            bytes.position += count*PixelSize;
        }
    }
    if (count)
    {
        result = fvm_bitmap_publish_write(target);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (count < area)
    {
        return raise_error(script.context, NativeEOFError, "End of ByteArray", FVM_AVM2_BYTES_EOF);
    }
    fvm_value_undefined(&out);
    return FVM_OK;
}
}


/* EN: Clip prevalidated coordinates with AVM2 rounding for both callers.
 * RU: Обрезать проверенные координаты с округлением AVM2 для обоих путей. */
void bitmap_pixel_bounds(FVM_BitmapRegion &region, const FVM_BitmapState &pixels)
{
    const double left = std::max(pixel_boundary(region.box[0]), 0.0);
    const double top = std::max(pixel_boundary(region.box[1]), 0.0);
    const double right = std::min(pixel_boundary(region.box[0] + region.box[2]),
                                  static_cast<double>(pixels.width));
    const double bottom = std::min(pixel_boundary(region.box[1] + region.box[3]),
                                   static_cast<double>(pixels.height));
    if (left < right && top < bottom)
    {
        region.sx = region.dx = static_cast<unsigned>(left);
        region.sy = region.dy = static_cast<unsigned>(top);
        region.width = static_cast<unsigned>(right - left);
        region.height = static_cast<unsigned>(bottom - top);
    }
}


/* EN/RU: See bitmap_argb.hpp. / См. bitmap_argb.hpp. */
void bitmap_export_argb(const FVM_BitmapState &bitmap, const FVM_BitmapRegion &region,
    unsigned char *destination, bool little)
{
    for (unsigned y = 0; y < region.height; ++y)
    {
        const unsigned char *row = bitmap.pixels.begin() +
            (static_cast<size_t>(region.sy + y) * bitmap.width + region.sx) * PixelSize;
        for (unsigned x = 0; x < region.width; ++x)
        {
            const unsigned char *pixel = row + x * PixelSize;
            const uint32_t color = (static_cast<uint32_t>(pixel[3]) << 24) |
                (static_cast<uint32_t>(pixel[0]) << 16) | (static_cast<uint32_t>(pixel[1]) << 8) | pixel[2];
            write_byte_word(destination, PixelSize, little, color);
            destination += PixelSize;
        }
    }
}


/* EN/RU: See bitmap_argb.hpp. / См. bitmap_argb.hpp. */
void bitmap_import_argb(FVM_BitmapState &bitmap, const FVM_BitmapRegion &region,
    const unsigned char *source, size_t count, bool little)
{
    size_t remaining = count;
    for (unsigned y = 0; remaining; ++y)
    {
        unsigned char *row = bitmap.pixels.begin() +
            (static_cast<size_t>(region.dy + y) * bitmap.width + region.dx) * PixelSize;
        const size_t columns = std::min(remaining, static_cast<size_t>(region.width));
        for (size_t x = 0; x < columns; ++x)
        {
            const uint32_t color = static_cast<uint32_t>(
                read_byte_word(source, PixelSize, little));
            unsigned char *pixel = row + x * PixelSize;
            pixel[0] = static_cast<unsigned char>(color >> 16);
            pixel[1] = static_cast<unsigned char>(color >> 8);
            pixel[2] = static_cast<unsigned char>(color);
            pixel[3] = bitmap.transparent ? static_cast<unsigned char>(color >> 24) : 255;
            bitmap_flash_rgb(pixel);
            source += PixelSize;
        }
        remaining -= columns;
    }
}


/* EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result bitmap_pixels_bytes(Script &script, FVM_Object &bitmap, FVM_Object &rectangle,
                               ByteArray *input, FVM_Value &out)
{
    FVM_BitmapRegion region;
    FVM_BitmapState *pixels = 0;
    const FVM_Result result = clip_pixel_rectangle(bitmap, rectangle, region, pixels);
    if (result != FVM_OK)
    {
        return result;
    }
    return input ? write_pixels(script, bitmap, *pixels, region, *input, out) :
        read_pixels(script, *pixels, region, out);
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result bitmap_fill_rectangle(FVM_Object &bitmap, FVM_Object &rectangle, uint32_t color, FVM_Value &out)
{
    const char *const fields[] = {"x", "y", "width", "height"};
    double box[4];
    const FVM_Result result = fvm_geometry_detail::numbers(bitmap.owner, &rectangle, fields, 4, box);
    if (result != FVM_OK)
    {
        return result;
    }
    fvm_value_undefined(&out);
    return fvm_bitmap_fill_box(bitmap,box,color,0);
}
}


/* [GC:] EN/RU: See bitmap_transfer.hpp. / См. bitmap_transfer.hpp. */
FVM_Result fvm_bitmap_fill_box(FVM_Object &bitmap, const double *box, uint32_t color,
    FVM_ExecutionWorkScope *work)
{
    FVM_BitmapState *pixels = fvm_bitmap_pixels(&bitmap);
    if (!pixels || pixels->disposed)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_BitmapRegion region;
    std::copy(box,box+4,region.box);
    fvm_avm2::bitmap_pixel_bounds(region,*pixels);
    if (work)
    {
        if (!region.width || !region.height)
        {
            return FVM_OK;
        }
        const FVM_Result charged = work->step(static_cast<size_t>(region.width)*region.height);
        if (charged != FVM_OK || fvm_bitmap_publish_write(bitmap) != FVM_OK)
        {
            return charged == FVM_OK ? FVM_ERROR : charged;
        }
    }
    const unsigned char rgba[] = {
        static_cast<unsigned char>(color >> 16),
        static_cast<unsigned char>(color >> 8),
        static_cast<unsigned char>(color),
        static_cast<unsigned char>(pixels->transparent ? color >> 24 : 255)
    };
    for (unsigned y = 0; y < region.height; ++y)
    {
        unsigned char *row = pixels->pixels.begin() +
            (static_cast<size_t>(region.dy + y) * pixels->width + region.dx) * sizeof(uint32_t);
        for (unsigned x = 0; x < region.width; ++x)
        {
            std::copy(rgba, rgba + sizeof(uint32_t), row + x * sizeof(uint32_t));
        }
    }
    return work ? FVM_OK : fvm_bitmap_publish_write(bitmap);
}
