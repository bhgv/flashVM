/* Copyright (c) 2026 bhgv
 * EN: Decode bounded self-contained PNG, JPEG and GIF image data into BitmapData.
 * RU: Декодировать ограниченные автономные данные PNG, JPEG и GIF в BitmapData.
 */
#include "bitmap_decode.hpp"
#include "bitmap_state.hpp"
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


/* EN: Map one base64 byte to its sextet, or -1 for an invalid byte.
 * RU: Преобразовать байт base64 в шесть бит либо вернуть -1. */
int sextet(unsigned char value)
{
    if (value >= 'A' && value <= 'Z')
    {
        return value - 'A';
    }
    if (value >= 'a' && value <= 'z')
    {
        return value - 'a' + 26;
    }
    if (value >= '0' && value <= '9')
    {
        return value - '0' + 52;
    }
    if (value == '+')
    {
        return 62;
    }
    if (value == '/')
    {
        return 63;
    }
    return -1;
}


/* EN: Decode exactly one bounded canonical base64 string into private bytes.
 * RU: Декодировать одну ограниченную каноническую строку base64 в частный буфер. */
bool unpack(const char *text, size_t length, fvm_detail::vector<unsigned char> &out)
{
    if (!text || !length || length % 4 || length > (FVM_BITMAP_DECODE_INPUT_LIMIT + 2U) / 3U * 4U)
    {
        return false;
    }
    out.reserve(length / 4 * 3);
    for (size_t offset = 0; offset < length; offset += 4)
    {
        int a = sextet(text[offset]);
        int b = sextet(text[offset + 1]);
        bool pad_c = text[offset + 2] == '=';
        bool pad_d = text[offset + 3] == '=';
        int c = pad_c ? 0 : sextet(text[offset + 2]);
        int d = pad_d ? 0 : sextet(text[offset + 3]);
        if (a < 0 || b < 0 || c < 0 || d < 0 ||
            ((pad_c || pad_d) && offset + 4 != length) ||
            (pad_c && (!pad_d || (b & 15))) || (pad_d && (c & 3)))
        {
            return false;
        }
        out.push_back((unsigned char)((a << 2) | (b >> 4)));
        if (!pad_c)
        {
            out.push_back((unsigned char)((b << 4) | (c >> 2)));
        }
        if (!pad_d)
        {
            out.push_back((unsigned char)((c << 6) | d));
        }
    }
    return out.size() <= FVM_BITMAP_DECODE_INPUT_LIMIT;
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
