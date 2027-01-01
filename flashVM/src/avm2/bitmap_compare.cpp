/* Copyright (c) 2026 bhgv
 * [GC:] EN: Compare live BitmapData buffers and construct a difference image on demand.
 * RU: Сравнить буферы BitmapData и создать изображение разницы при необходимости.
 */
#include "bitmap.hpp"
#include "bitmap_difference.hpp"
#include "activation.hpp"
#include "../standard/bitmap_state.hpp"
#include <cstring>

namespace fvm_avm2
{
namespace
{
const int WidthMismatch = -3;  /* Player 9 result when widths differ. */
const int HeightMismatch = -4; /* Player 9 result when only heights differ. */
const size_t Channels = 4;     /* Bytes in one native straight RGBA pixel. */
const size_t Alpha = 3;        /* Offset of alpha within a native pixel. */
const unsigned char Opaque = 255; /* Maximum channel value. */
const size_t WorkBytes = 4096; /* RGBA bytes compared per work unit. */


/* EN: Store the modulo-256 color difference of two known unequal pixels.
 * Alpha-only differences are white with the difference stored as alpha.
 * RU: Записать разность неравных пикселей по модулю 256. При разнице лишь в
 * альфе записать белый цвет и поместить разницу в альфу. */
void difference(const unsigned char *left, const unsigned char *right, unsigned char *out)
{
    const bool rgb_differs = std::memcmp(left, right, Alpha) != 0;
    for (size_t channel = 0; channel < Alpha; ++channel)
    {
        out[channel] = rgb_differs ? static_cast<unsigned char>(left[channel] - right[channel]) : Opaque;
    }
    out[Alpha] = rgb_differs ? Opaque : static_cast<unsigned char>(left[Alpha] - right[Alpha]);
}
}


/* [GC:] EN/RU: See bitmap_difference.hpp. / См. bitmap_difference.hpp. */
FVM_Result bitmap_difference(FVM_ExecutionWorkScope &work, const FVM_BitmapState &a,
    const FVM_BitmapState &b, size_t limit, int &code, fvm_detail::vector<unsigned char> &pixels)
{
    code = 0;
    if (a.width != b.width || a.height != b.height)
    {
        code = a.width != b.width ? WidthMismatch : HeightMismatch;
        return FVM_OK;
    }
    if (&a == &b)
    {
        return FVM_OK;
    }
    for (size_t start = 0; start < a.pixels.size(); start += WorkBytes)
    {
        const FVM_Result budget = work.step();
        if (budget != FVM_OK)
        {
            return budget;
        }
        const size_t remaining = a.pixels.size() - start;
        const size_t count = remaining < WorkBytes ? remaining : WorkBytes;
        if (!std::memcmp(a.pixels.begin() + start, b.pixels.begin() + start, count))
        {
            continue;
        }
        if (pixels.empty())
        {
            if (a.pixels.size() > limit)
            {
                return FVM_OUT_OF_MEMORY;
            }
            pixels.resize(a.pixels.size());
        }
        for (size_t i = start; i < start + count; i += Channels)
        {
            const unsigned char *first = a.pixels.begin() + i;
            const unsigned char *second = b.pixels.begin() + i;
            if (std::memcmp(first, second, Channels))
            {
                difference(first, second, pixels.begin() + i);
            }
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result compare_bitmaps(Script &script, FVM_Object &left, FVM_Object &right, FVM_Value &out)
{
    const FVM_BitmapState &a = *fvm_bitmap_pixels(&left);
    const FVM_BitmapState &b = *fvm_bitmap_pixels(&right);
    fvm_detail::vector<unsigned char> pixels;
    int code;
    const FVM_Result status = bitmap_difference(script.work, a, b, a.pixels.size(), code, pixels);
    if (status != FVM_OK)
    {
        return status;
    }
    if (pixels.empty())
    {
        fvm_value_number(&out, code);
        return FVM_OK;
    }
    return fvm_bitmap_create_pixels(script.context, a.width, a.height, true, pixels, &out);
}
}
