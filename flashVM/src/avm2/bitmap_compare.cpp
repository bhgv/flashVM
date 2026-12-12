/* Copyright (c) 2026 bhgv
 * [GC:] EN: Compare live BitmapData buffers and construct a difference image on demand.
 * RU: Сравнить буферы BitmapData и создать изображение разницы при необходимости.
 */
#include "bitmap.hpp"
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


/* [GC:] EN/RU: See bitmap.hpp. / См. bitmap.hpp. */
FVM_Result compare_bitmaps(Script &script, FVM_Object &left, FVM_Object &right, FVM_Value &out)
{
    const FVM_BitmapState &a = *fvm_bitmap_pixels(&left);
    const FVM_BitmapState &b = *fvm_bitmap_pixels(&right);
    if (a.width != b.width || a.height != b.height)
    {
        fvm_value_number(&out, a.width != b.width ? WidthMismatch : HeightMismatch);
        return FVM_OK;
    }
    fvm_value_number(&out, 0);
    if (&left == &right)
    {
        return FVM_OK;
    }
    fvm_detail::vector<unsigned char> pixels;
    for (size_t i = 0; i < a.pixels.size(); i += Channels)
    {
        if (i % WorkBytes == 0)
        {
            const FVM_Result budget = script.work.step();
            if (budget != FVM_OK)
            {
                return budget;
            }
        }
        const unsigned char *first = a.pixels.begin() + i;
        const unsigned char *second = b.pixels.begin() + i;
        if (std::memcmp(first, second, Channels) != 0)
        {
            if (pixels.empty())
            {
                pixels.resize(a.pixels.size());
            }
            difference(first, second, pixels.begin() + i);
        }
    }
    if (pixels.empty())
    {
        return FVM_OK;
    }
    return fvm_bitmap_create_pixels(script.context, a.width, a.height, true, pixels, &out);
}
}
