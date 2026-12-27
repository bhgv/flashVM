/* Copyright (c) 2026 bhgv
 * EN: Bounded disjoint bulk-copy kernels, preserving libc for other sizes.
 * RU: Векторные ядра непересекающегося копирования; остальные объёмы — libc.
 */
#include "compute_acceleration.h"
#include "compute_isa.hpp"
#include <cstring>
#if defined(FVM_COMPUTE_X86)
#include <immintrin.h>
#elif defined(FVM_COMPUTE_NEON)
#include <arm_neon.h>
#endif

namespace
{
#if defined(FVM_COMPUTE_X86)
/* EN: Unaligned SSE2 transfer of complete vectors, then exact byte tail.
 * RU: SSE2 перенос полных невыравненных векторов и точного хвоста. */
FVM_TARGET_SSE2 void copy_sse2(unsigned char *dst, const unsigned char *src, size_t size)
{
    while (size >= 64U)
    {
        const __m128i a = _mm_loadu_si128(reinterpret_cast<const __m128i *>(src));
        const __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i *>(src + 16U));
        const __m128i c = _mm_loadu_si128(reinterpret_cast<const __m128i *>(src + 32U));
        const __m128i d = _mm_loadu_si128(reinterpret_cast<const __m128i *>(src + 48U));
        _mm_storeu_si128(reinterpret_cast<__m128i *>(dst), a);
        _mm_storeu_si128(reinterpret_cast<__m128i *>(dst + 16U), b);
        _mm_storeu_si128(reinterpret_cast<__m128i *>(dst + 32U), c);
        _mm_storeu_si128(reinterpret_cast<__m128i *>(dst + 48U), d);
        dst += 64U;
        src += 64U;
        size -= 64U;
    }
    while (size >= 16U)
    {
        const __m128i block = _mm_loadu_si128(reinterpret_cast<const __m128i *>(src));
        _mm_storeu_si128(reinterpret_cast<__m128i *>(dst), block);
        dst += 16U;
        src += 16U;
        size -= 16U;
    }
    std::memcpy(dst, src, size);
}
#endif

#if defined(FVM_COMPUTE_AVX2)
/* EN: Unaligned AVX2, 32 bytes per full load/store; no overread.
 * RU: AVX2, 32 байта в полном векторе; без чтения за границей. */
FVM_TARGET_AVX2 void copy_avx2(unsigned char *dst, const unsigned char *src, size_t size)
{
    while (size >= 128U)
    {
        const __m256i a = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(src));
        const __m256i b = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(src + 32U));
        const __m256i c = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(src + 64U));
        const __m256i d = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(src + 96U));
        _mm256_storeu_si256(reinterpret_cast<__m256i *>(dst), a);
        _mm256_storeu_si256(reinterpret_cast<__m256i *>(dst + 32U), b);
        _mm256_storeu_si256(reinterpret_cast<__m256i *>(dst + 64U), c);
        _mm256_storeu_si256(reinterpret_cast<__m256i *>(dst + 96U), d);
        dst += 128U;
        src += 128U;
        size -= 128U;
    }
    while (size >= 32U)
    {
        const __m256i block = _mm256_loadu_si256(reinterpret_cast<const __m256i *>(src));
        _mm256_storeu_si256(reinterpret_cast<__m256i *>(dst), block);
        dst += 32U;
        src += 32U;
        size -= 32U;
    }
    _mm256_zeroupper();
    std::memcpy(dst, src, size);
}
#endif

#if defined(FVM_COMPUTE_NEON)
/* EN: Transfer complete 128-bit Advanced SIMD vectors and exact tail.
 * RU: Перенос полных SIMD-векторов 128 бит и точного хвоста. */
void copy_neon(unsigned char *dst, const unsigned char *src, size_t size)
{
    while (size >= 64U)
    {
        const uint8x16_t a = vld1q_u8(src);
        const uint8x16_t b = vld1q_u8(src + 16U);
        const uint8x16_t c = vld1q_u8(src + 32U);
        const uint8x16_t d = vld1q_u8(src + 48U);
        vst1q_u8(dst, a);
        vst1q_u8(dst + 16U, b);
        vst1q_u8(dst + 32U, c);
        vst1q_u8(dst + 48U, d);
        dst += 64U;
        src += 64U;
        size -= 64U;
    }
    while (size >= 16U)
    {
        vst1q_u8(dst, vld1q_u8(src));
        dst += 16U;
        src += 16U;
        size -= 16U;
    }
    std::memcpy(dst, src, size);
}
#endif
}


/* EN/RU: See compute_acceleration.h / См. compute_acceleration.h. */
void fvm_port_copy_disjoint(unsigned int backend, void *destination,
    const void *source, size_t size)
{
    if (!size)
    {
        return;
    }
    if (size >= FVM_VECTOR_COPY_MIN && size <= FVM_VECTOR_COPY_MAX)
    {
        unsigned char *dst = static_cast<unsigned char *>(destination);
        const unsigned char *src = static_cast<const unsigned char *>(source);
#if defined(FVM_COMPUTE_AVX2)
        if (backend == FVM_ACCELERATION_AVX2)
        {
            copy_avx2(dst, src, size);
            return;
        }
#endif
#if defined(FVM_COMPUTE_X86)
        if (backend == FVM_ACCELERATION_SSE2)
        {
            copy_sse2(dst, src, size);
            return;
        }
#endif
#if defined(FVM_COMPUTE_NEON)
        if (backend == FVM_ACCELERATION_NEON)
        {
            copy_neon(dst, src, size);
            return;
        }
#endif
        (void)dst;
        (void)src;
    }
    (void)backend;
    std::memcpy(destination, source, size);
}
