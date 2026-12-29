/* Copyright (c) 2026 bhgv
 * EN: Classify complete RGBA blocks using only instructions guaranteed by the target.
 * RU: Различать полные блоки RGBA только командами, гарантированными целевой архитектурой.
 */
#ifndef FVM_PORT_RASTER_OVER_BLOCKS_H
#define FVM_PORT_RASTER_OVER_BLOCKS_H
#include <string.h>

#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#define FVM_OVER_SSE2 1 /* Four RGBA pixels per unaligned load. */
#elif defined(__aarch64__) && defined(__ARM_NEON)
#include <arm_neon.h>
#define FVM_OVER_NEON 1 /* Four independent byte lanes per pixel. */
#endif

#define FVM_OVER_BLOCK_PIXELS 16U /* One 64-byte block in straight-alpha RGBA. */
#define FVM_OVER_ALPHA_BITS 0x8888 /* The fourth byte of each pixel in an SSE2 comparison. */


/* EN: Skip a transparent block or copy a fully opaque one. Mixed alpha leaves dst
 * untouched and returns zero for the exact pixel blender. Both spans hold 16 pixels.
 * RU: Пропустить прозрачный блок или скопировать непрозрачный. При смешанной альфе
 * не менять dst и вернуть ноль для точного смешивания. Оба участка содержат 16 пикселей. */
static int fvm_port_over_block(unsigned char *dst, const unsigned char *src)
{
#if defined(FVM_OVER_SSE2)
    const __m128i a = _mm_loadu_si128((const __m128i *)(const void *)src);
    const __m128i b = _mm_loadu_si128((const __m128i *)(const void *)(src + 16));
    const __m128i c = _mm_loadu_si128((const __m128i *)(const void *)(src + 32));
    const __m128i d = _mm_loadu_si128((const __m128i *)(const void *)(src + 48));
    const __m128i any = _mm_or_si128(_mm_or_si128(a, b), _mm_or_si128(c, d));
    const __m128i all = _mm_and_si128(_mm_and_si128(a, b), _mm_and_si128(c, d));
    if ((_mm_movemask_epi8(_mm_cmpeq_epi8(any, _mm_setzero_si128())) & FVM_OVER_ALPHA_BITS) == FVM_OVER_ALPHA_BITS)
    {
        return 1;
    }
    if ((_mm_movemask_epi8(_mm_cmpeq_epi8(all, _mm_set1_epi8(-1))) & FVM_OVER_ALPHA_BITS) != FVM_OVER_ALPHA_BITS)
    {
        return 0;
    }
    _mm_storeu_si128((__m128i *)(void *)dst, a);
    _mm_storeu_si128((__m128i *)(void *)(dst + 16), b);
    _mm_storeu_si128((__m128i *)(void *)(dst + 32), c);
    _mm_storeu_si128((__m128i *)(void *)(dst + 48), d);
#elif defined(FVM_OVER_NEON)
    const uint8x16x4_t rgba = vld4q_u8(src);
    if (!vmaxvq_u8(rgba.val[3]))
    {
        return 1;
    }
    if (vminvq_u8(rgba.val[3]) != 255)
    {
        return 0;
    }
    vst4q_u8(dst, rgba);
#else
    unsigned i;
    const unsigned alpha = src[3];
    if (alpha && alpha != 255)
    {
        return 0;
    }
    for (i = 1; i < FVM_OVER_BLOCK_PIXELS; ++i)
    {
        if (src[i * 4 + 3] != alpha)
        {
            return 0;
        }
    }
    if (alpha)
    {
        memcpy(dst, src, FVM_OVER_BLOCK_PIXELS * 4);
    }
#endif
    return 1;
}
#endif
