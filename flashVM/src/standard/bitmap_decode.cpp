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

    Image() : pixels(0)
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


/* EN: Identify a complete image by signature and decode within the pixel budget.
 * RU: Определить формат по сигнатуре и декодировать в пределах бюджета пикселей. */
FVM_Result decode(const unsigned char *bytes, size_t size, unsigned &width, unsigned &height, Image &image)
{
    size_t limit = FVM_BITMAP_DECODE_RGBA_LIMIT;
    if (size >= 8 && !std::memcmp(bytes, "\211PNG\r\n\032\n", 8))
    {
        return fvm_swf_decode_png(bytes, size, limit, &width, &height, &image.pixels);
    }
    if (size >= 6 && !std::memcmp(bytes, "GIF89a", 6))
    {
        return fvm_swf_decode_gif(bytes, size, limit, &width, &height, &image.pixels);
    }
    if (size >= 2 && bytes[0] == 255 && bytes[1] == 216)
    {
        return fvm_swf_decode_jpeg(bytes, size, limit, &width, &height, &image.pixels);
    }
    return FVM_UNSUPPORTED;
}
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
        Image image;
        unsigned width = 0, height = 0;
        FVM_Result result = decode(bytes.begin(), bytes.size(), width, height, image);
        if (result != FVM_OK)
        {
            return result == FVM_OUT_OF_MEMORY ? result : FVM_OK;
        }
        fvm_detail::vector<unsigned char> pixels;
        pixels.assign(image.pixels, image.pixels + (size_t)width * height * 4);
        return fvm_bitmap_create_pixels(context, width, height, true, pixels, out);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
