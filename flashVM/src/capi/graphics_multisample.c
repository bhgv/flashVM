/* Copyright (c) 2026 bhgv
 * EN: Deterministic reference CPU sample offsets, clear and RGBA8 resolve.
 * RU: Детерминированные смещения проб CPU, очистка и resolve RGBA8.
 */
#include "graphics_multisample_private.h"
#include "flashvm/graphics_multisample.h"
#include <string.h>


/* EN/RU: Contract/Договор — graphics_multisample_private.h. */
void fvm_graphics_multisample_clear(FVM_GraphicsDevice *device, FVM_RasterColor color)
{
    size_t i;
    for (i = 0; i < (size_t)device->sample_color_bytes; i += FVM_REFERENCE_RGBA_BYTES)
    {
        unsigned char *pixel = device->reference_colors + i;
        pixel[0] = color.r;
        pixel[1] = color.g;
        pixel[2] = color.b;
        pixel[3] = color.a;
    }
}


/* EN/RU: Contract/Договор — graphics_multisample_private.h. */
void fvm_graphics_multisample_resolve(const unsigned char *samples,
    unsigned char *resolved, size_t pixel_count, unsigned int sample_count)
{
    size_t i;
    for (i = 0; i < pixel_count; ++i)
    {
        unsigned int lane;
        for (lane = 0; lane < FVM_REFERENCE_RGBA_BYTES; ++lane)
        {
            unsigned int sum = 0;
            unsigned int s;
            for (s = 0; s < sample_count; ++s)
            {
                sum += samples[s * FVM_REFERENCE_RGBA_BYTES + lane];
            }
            resolved[lane] = (unsigned char)((sum + sample_count / 2U) / sample_count);
        }
        samples += sample_count * FVM_REFERENCE_RGBA_BYTES;
        resolved += FVM_REFERENCE_RGBA_BYTES;
    }
}


/* EN/RU: Contract/Договор — graphics_multisample_private.h. */
int fvm_graphics_multisample_valid(unsigned int samples)
{
    return samples == FVM_GRAPHICS_REFERENCE_SAMPLE_1 ||
        samples == FVM_GRAPHICS_REFERENCE_SAMPLE_2 ||
        samples == FVM_GRAPHICS_REFERENCE_SAMPLE_4 ||
        samples == FVM_GRAPHICS_REFERENCE_SAMPLE_8;
}


/* EN/RU: Contract/Договор — graphics_multisample_private.h. */
void fvm_graphics_multisample_expand(unsigned char *pixels,
    size_t pixel_count, unsigned int samples)
{
    while (pixel_count)
    {
        unsigned char rgba[FVM_REFERENCE_RGBA_BYTES];
        unsigned int s;
        const size_t p = --pixel_count;
        memcpy(rgba, pixels + p * FVM_REFERENCE_RGBA_BYTES, sizeof(rgba));
        for (s = 0; s < samples; ++s)
        {
            memcpy(pixels + (p * samples + s) * FVM_REFERENCE_RGBA_BYTES, rgba, sizeof(rgba));
        }
    }
}


/* EN/RU: Contract/Договор — graphics_multisample_private.h. */
void fvm_graphics_multisample_offset(unsigned int count, unsigned int index,
    double *x, double *y)
{
    static const double pattern[FVM_GRAPHICS_REFERENCE_SAMPLE_4][2] = {
        {0.375, 0.125}, {0.875, 0.375}, {0.125, 0.625}, {0.625, 0.875}
    }; /* Rotated grid, pixel-local fractions / Поворотная сетка. */
    static const double pattern8[FVM_GRAPHICS_REFERENCE_SAMPLE_8][2] = {
        {0.0625, 0.6875}, {0.1875, 0.1875}, {0.3125, 0.9375}, {0.4375, 0.4375},
        {0.5625, 0.5625}, {0.6875, 0.0625}, {0.8125, 0.8125}, {0.9375, 0.3125}
    }; /* Stratified symmetric grid / Симметричная сетка по слоям. */
    if (count == FVM_GRAPHICS_REFERENCE_SAMPLE_8)
    {
        *x = pattern8[index][0];
        *y = pattern8[index][1];
    }
    else if (count == FVM_GRAPHICS_REFERENCE_SAMPLE_4)
    {
        *x = pattern[index][0];
        *y = pattern[index][1];
    }
    else if (count == FVM_GRAPHICS_REFERENCE_SAMPLE_2)
    {
        *x = index ? 0.75 : 0.25;
        *y = *x;
    }
    else
    {
        *x = 0.5;
        *y = 0.5;
    }
}


/* EN/RU: Contract/Договор — graphics_multisample.h. */
FVM_API unsigned int fvm_graphics_device_reference_samples(const FVM_GraphicsDevice *device)
{
    if (!device || device->info.lost || !device->info.width)
    {
        return 0;
    }
    return device->target.texture.token ? device->target.sample_count : device->reference_sample_count;
}
