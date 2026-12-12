/* Copyright (c) 2026 bhgv
 * [GC:] EN: Copy clipped ARGB rows between BitmapData and owner-local ByteArray buffers.
 * RU: Копировать обрезанные строки ARGB между BitmapData и локальными буферами ByteArray.
 */
#include "bitmap.hpp"
#include "activation.hpp"
#include "byte_array.hpp"
#include "byte_array_ids.h"
#include "host_bindings.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/bitmap_region.hpp"
#include "flashvm/stage.h"
#include <algorithm>

namespace fvm_avm2
{
namespace
{
const size_t PixelSize = sizeof(uint32_t); /* Bytes per native RGBA pixel and exported ARGB word. */

#include "bitmap_alpha_factors.inc"


/* EN: Round one channel through Flash Player's premultiplied byte representation.
 * RU: Округлить один канал через представление Flash Player с умножением на альфу. */
unsigned char flash_channel(unsigned char channel, unsigned char alpha)
{
    const uint32_t premultiplied = (static_cast<uint32_t>(channel) * alpha + 127U) / 255U;
    return static_cast<unsigned char>((premultiplied * FlashAlphaFactor[alpha] + 0x8000U) >> 16);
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
    unsigned char *destination = bytes.data.begin();
    for (unsigned y = 0; y < region.height; ++y)
    {
        const unsigned char *row = bitmap.pixels.begin() +
            (static_cast<size_t>(region.sy + y) * bitmap.width + region.sx) * PixelSize;
        for (unsigned x = 0; x < region.width; ++x)
        {
            const unsigned char *pixel = row + x * PixelSize;
            const uint32_t color = (static_cast<uint32_t>(pixel[3]) << 24) |
                (static_cast<uint32_t>(pixel[0]) << 16) | (static_cast<uint32_t>(pixel[1]) << 8) | pixel[2];
            write_byte_word(destination, PixelSize, bytes.little, color);
            destination += PixelSize;
        }
    }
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
FVM_Result write_pixels(Script &script, FVM_BitmapState &bitmap, const FVM_BitmapRegion &region,
                         ByteArray &bytes, FVM_Value &out)
{
    const size_t area = static_cast<size_t>(region.width) * region.height;
    const size_t count = std::min(area, bytes.available() / PixelSize);
    FVM_Result result = charge_byte_array(script, count * PixelSize);
    if (result != FVM_OK)
    {
        return result;
    }
    size_t remaining = count;
    for (unsigned y = 0; remaining; ++y)
    {
        unsigned char *row = bitmap.pixels.begin() +
            (static_cast<size_t>(region.dy + y) * bitmap.width + region.dx) * PixelSize;
        const size_t columns = std::min(remaining, static_cast<size_t>(region.width));
        for (size_t x = 0; x < columns; ++x)
        {
            const uint32_t color = static_cast<uint32_t>(
                read_byte_word(bytes.data.begin() + bytes.position, PixelSize, bytes.little));
            unsigned char *pixel = row + x * PixelSize;
            pixel[0] = static_cast<unsigned char>(color >> 16);
            pixel[1] = static_cast<unsigned char>(color >> 8);
            pixel[2] = static_cast<unsigned char>(color);
            pixel[3] = bitmap.transparent ? static_cast<unsigned char>(color >> 24) : 255;
            if (pixel[3] != 255)
            {
                pixel[0] = flash_channel(pixel[0], pixel[3]);
                pixel[1] = flash_channel(pixel[1], pixel[3]);
                pixel[2] = flash_channel(pixel[2], pixel[3]);
            }
            bytes.position += PixelSize;
        }
        remaining -= columns;
    }
    if (count)
    {
        result = fvm_stage_request_update(script.context);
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


/* EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result bitmap_pixels_bytes(Script &script, FVM_Object &bitmap, FVM_Object &rectangle,
                               ByteArray *input, FVM_Value &out)
{
    const char *const fields[] = {"x", "y", "width", "height"};
    FVM_BitmapRegion region;
    FVM_Result result = fvm_geometry_detail::numbers(script.context, &rectangle, fields, 4, region.box);
    if (result != FVM_OK)
    {
        return result;
    }
    region.source = &bitmap;
    region.destination[0] = region.box[0];
    region.destination[1] = region.box[1];
    FVM_BitmapState *pixels = 0, *source = 0;
    result = fvm_bitmap_region_clip(&bitmap, region, pixels, source);
    if (result != FVM_OK)
    {
        return result;
    }
    return input ? write_pixels(script, *pixels, region, *input, out) :
        read_pixels(script, *source, region, out);
}
}
