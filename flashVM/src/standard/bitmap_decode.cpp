/* Copyright (c) 2026 bhgv
 * EN: Decode bounded self-contained PNG, JPEG and GIF image data into BitmapData.
 * RU: Декодировать ограниченные автономные данные PNG, JPEG и GIF в BitmapData.
 */
#include "bitmap_decode.hpp"
#include "bitmap_state.hpp"
#include "flashvm/binary_text.h"
#include "../capi/swf_image_internal.h"
#include "../capi/swf_jpeg_internal.h"
#include <cstdlib>
#include <cstring>

namespace
{


/* EN: Own the malloc-allocated RGBA data returned by a native codec.
 * RU: Владеть RGBA-данными, которые нативный декодер выделил через malloc. */
struct Image
{
    unsigned char *pixels; /* Borrowed by BitmapData creation until commit. */
    int has_alpha;         /* Source transparency used by the AS3 Loader. */

    Image() : pixels(0), has_alpha(1)
    {
    }

    ~Image()
    {
        std::free(pixels);
    }
};


/* EN: Validate the borrowed counted base64 text with the common codec;
 * allocate only the exact decoded size within the existing image budget.
 * Empty or malformed image input remains rejected, before any pixel decoding.
 * RU: Проверить заимствованный base64 общего кодека и выделить ровно
 * декодированный размер в прежнем лимите изображений. Пустой и ошибочный
 * ввод по-прежнему отклоняется до декодирования пикселей. */
bool unpack(const char *text, size_t length, fvm_detail::vector<unsigned char> &out)
{
    size_t size = 0;
    if (!text || !length || length > (FVM_BITMAP_DECODE_INPUT_LIMIT + 2U) / 3U * 4U ||
        fvm_binary_text_decode(FVM_BINARY_TEXT_BASE64, text, length, 0, 0, &size) != FVM_OK ||
        size > FVM_BITMAP_DECODE_INPUT_LIMIT)
    {
        return false;
    }
    out.resize(size);
    return fvm_binary_text_decode(FVM_BINARY_TEXT_BASE64, text, length,
        out.begin(), out.size(), &size) == FVM_OK;
}


/* EN: Dispatch a recognized format within the shared pixel budget.
 * RU: Декодировать распознанный формат в пределах общего бюджета пикселей. */
FVM_Result decode(FVM_BitmapImageFormat format, const unsigned char *bytes, size_t size,
                  unsigned &width, unsigned &height, Image &image)
{
    size_t limit = FVM_BITMAP_DECODE_RGBA_LIMIT;
    switch (format)
    {
    case FVM_BITMAP_IMAGE_PNG:
        return fvm_swf_decode_png_alpha(bytes, size, limit, &width, &height, &image.pixels, &image.has_alpha);
    case FVM_BITMAP_IMAGE_GIF:
        return fvm_swf_decode_gif(bytes, size, limit, &width, &height, &image.pixels);
    case FVM_BITMAP_IMAGE_JPEG:
        image.has_alpha = 0;
        return fvm_swf_decode_jpeg(bytes, size, limit, &width, &height, &image.pixels);
    default:
        return FVM_UNSUPPORTED;
    }
}


/* [GC:] EN: Publish copied RGBA as BitmapData with the supplied transparency mode.
 * RU: Выдать копию RGBA как BitmapData с заданным режимом прозрачности. */
FVM_Result bitmap_data(FVM_Context *context, unsigned width, unsigned height, const Image &image,
                       bool transparent, FVM_Value &out)
{
    fvm_detail::vector<unsigned char> pixels;
    pixels.assign(image.pixels, image.pixels + static_cast<size_t>(width) * height * 4);
    return fvm_bitmap_create_pixels(context, width, height, transparent, pixels, &out);
}
}


/* EN/RU: See bitmap_decode.hpp. / См. bitmap_decode.hpp. */
FVM_BitmapImageFormat fvm_bitmap_image_format(const unsigned char *bytes, size_t size)
{
    if (size >= 8 && !std::memcmp(bytes, "\211PNG\r\n\032\n", 8))
    {
        return FVM_BITMAP_IMAGE_PNG;
    }
    if (size >= 6 && (!std::memcmp(bytes, "GIF87a", 6) || !std::memcmp(bytes, "GIF89a", 6)))
    {
        return FVM_BITMAP_IMAGE_GIF;
    }
    return size >= 2 && bytes[0] == 255 && bytes[1] == 216 ? FVM_BITMAP_IMAGE_JPEG : FVM_BITMAP_IMAGE_UNKNOWN;
}


/* [GC:] EN/RU: See bitmap_decode.hpp. / См. bitmap_decode.hpp. */
FVM_Result fvm_bitmap_decode_bytes(FVM_Context *context, FVM_BitmapImageFormat format,
                                   const unsigned char *bytes, size_t size, FVM_Value &out)
{
    Image image;
    unsigned width = 0, height = 0;
    const FVM_Result result = decode(format, bytes, size, width, height, image);
    return result == FVM_OK ? bitmap_data(context, width, height, image, image.has_alpha != 0, out) : result;
}


/* EN: See bitmap_decode.hpp. A successful result owns independent RGBA pixels.
 * RU: См. bitmap_decode.hpp. Успешный результат владеет отдельными RGBA-пикселями. */
FVM_Result fvm_bitmap_decode(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    if (argc != 1 || args[0].type != FVM_VALUE_STRING)
    {
        return FVM_OK;
    }
    try
    {
        fvm_detail::vector<unsigned char> bytes;
        if (!unpack(args[0].string, fvm_value_string_size(args), bytes))
        {
            return FVM_OK;
        }
        const FVM_BitmapImageFormat format = fvm_bitmap_image_format(bytes.begin(), bytes.size());
        Image image;
        unsigned width = 0, height = 0;
        const FVM_Result result = decode(format, bytes.begin(), bytes.size(), width, height, image);
        if (result != FVM_OK)
        {
            return result == FVM_OUT_OF_MEMORY ? result : FVM_OK;
        }
        return bitmap_data(context, width, height, image, true, *out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
