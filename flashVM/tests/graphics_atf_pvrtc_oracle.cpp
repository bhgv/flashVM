/* Copyright (c) 2026 bhgv
 * EN: Optional external PowerVR SDK byte comparison, not a graphics dependency.
 * RU: Необязательное сравнение с PowerVR SDK, не зависимость графики.
 */
extern "C" {
#include "../src/capi/graphics_atf_private.h"
}
#include "PVRTDecompress.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>


/* EN/RU: Deterministic generated input, no saved binary fixture /
 * Детерминированный вход, без бинарной фикстуры. dimensions: logical / размеры;
 * seed: test generator state / состояние; count: compared pixels / число. */
static bool compare(unsigned int w, unsigned int h, uint32_t seed, size_t &count)
{
    uint32_t wire[64U * 64U / 8U]; /* Aligned source for SDK / Выравнивание SDK. */
    unsigned char actual[64U * 64U * 4U]; /* FlashVM pixels / Пиксели VM. */
    unsigned char expected[sizeof(actual)]; /* SDK pixels / Пиксели SDK. */
    size_t bytes = (w < 8U ? 8U : w) * (h < 8U ? 8U : h) / 2U;
    size_t i;
    FvmAtfLevel level;
    memset(&level, 0, sizeof(level));
    level.width = w;
    level.height = h;
    level.pvrtc = reinterpret_cast<unsigned char *>(wire);
    for (i = 0; i < bytes; ++i)
    {
        seed = seed * UINT32_C(1664525) + UINT32_C(1013904223);
        reinterpret_cast<unsigned char *>(wire)[i] = static_cast<unsigned char>(seed >> 24U);
    }
    pvr::PVRTDecompressPVRTC(wire, 0U, w, h, expected);
    fvm_atf_decode_pvrtc(&level, FVM_GRAPHICS_ATF_RAW_DXT5, actual);
    for (i = 0; i < static_cast<size_t>(w) * h * 4U; ++i)
    {
        if (actual[i] != expected[i])
        {
            fprintf(stderr, "PVRTC %ux%u byte %lu actual %u expected %u\n",
                w, h, static_cast<unsigned long>(i), actual[i], expected[i]);
            return false;
        }
    }
    count += static_cast<size_t>(w) * h;
    fvm_atf_decode_pvrtc(&level, FVM_GRAPHICS_ATF_RAW_DXT1, actual);
    for (i = 0; i < static_cast<size_t>(w) * h * 4U; ++i)
    {
        if (actual[i] != (i % 4U == 3U ? 255U : expected[i]))
        {
            fprintf(stderr, "PVRTC opaque %ux%u byte %lu mismatch\n", w, h, static_cast<unsigned long>(i));
            return false;
        }
    }
    count += static_cast<size_t>(w) * h;
    return true;
}


/* EN/RU: Compare every power-of-two pair and 12 independent seeds /
 * Сравнить все пары степеней двойки и 12 начальных состояний. */
int main()
{
    unsigned int w, h, seed;
    size_t count = 0;
    uint32_t endian = 1U;
    if (*reinterpret_cast<unsigned char *>(&endian) != 1U)
    {
        return 77; /* SDK uses native LE words / SDK использует LE. */
    }
    for (w = 1U; w <= 64U; w *= 2U)
    {
        for (h = 1U; h <= 64U; h *= 2U)
        {
            for (seed = 1U; seed <= 12U; ++seed)
            {
                if (!compare(w, h, seed, count))
                {
                    return 1;
                }
            }
        }
    }
    printf("PVRTC1 4bpp legacy PowerVR SDK comparison: %lu exact RGBA pixels\n",
        static_cast<unsigned long>(count));
    return 0;
}
