/* Copyright (c) 2026 bhgv
 * EN: Actual vectorized complex butterflies and a numerically matching scalar path.
 * RU: Векторные комплексные бабочки и согласованный скалярный путь.
 */
#include "compute_acceleration.h"
#include "compute_isa.hpp"
#if defined(FVM_COMPUTE_X86)
#include <immintrin.h>
#elif defined(FVM_COMPUTE_NEON)
#include <arm_neon.h>
#endif

namespace
{
/* EN: Transform [start,half) of one block, also the SIMD tail.
 * RU: Преобразовать [start,half) блока, включая хвост SIMD. */
void scalar(double *real, double *imag, unsigned int half, unsigned int start,
    const double *cosine, const double *sine, bool inverse)
{
    for (unsigned int k = start; k < half; ++k)
    {
        const unsigned int b = k + half;
        const double c = cosine[k], s = inverse ? sine[k] : -sine[k];
        const double r = real[b] * c - imag[b] * s;
        const double im = real[b] * s + imag[b] * c;
        real[b] = real[k] - r;
        imag[b] = imag[k] - im;
        real[k] += r;
        imag[k] += im;
    }
}

#if defined(FVM_COMPUTE_X86)
/* EN: Two butterflies per SSE2 vector, unaligned checked extents.
 * RU: Две бабочки на вектор SSE2, без требования выравнивания. */
FVM_TARGET_SSE2 void sse2(double *real, double *imag, unsigned int length,
    unsigned int half, const double *cosine, const double *sine, bool inverse)
{
    const __m128d zero = _mm_setzero_pd();
    for (unsigned int base = 0; base < length; base += 2U * half)
    {
        unsigned int k = 0;
        for (; k + 2U <= half; k += 2U)
        {
            const unsigned int a = base + k, b = a + half;
            const __m128d c = _mm_loadu_pd(cosine + k);
            __m128d s = _mm_loadu_pd(sine + k);
            if (!inverse)
            {
                s = _mm_sub_pd(zero, s);
            }
            const __m128d br = _mm_loadu_pd(real + b), bi = _mm_loadu_pd(imag + b);
            const __m128d ar = _mm_loadu_pd(real + a), ai = _mm_loadu_pd(imag + a);
            const __m128d r = _mm_sub_pd(_mm_mul_pd(br, c), _mm_mul_pd(bi, s));
            const __m128d im = _mm_add_pd(_mm_mul_pd(br, s), _mm_mul_pd(bi, c));
            _mm_storeu_pd(real + b, _mm_sub_pd(ar, r));
            _mm_storeu_pd(imag + b, _mm_sub_pd(ai, im));
            _mm_storeu_pd(real + a, _mm_add_pd(ar, r));
            _mm_storeu_pd(imag + a, _mm_add_pd(ai, im));
        }
        scalar(real + base, imag + base, half, k, cosine, sine, inverse);
    }
}
#endif

#if defined(FVM_COMPUTE_AVX2)
/* EN: Four FP64 butterflies per AVX2 vector; no FMA rounding dependency.
 * RU: Четыре FP64-бабочки AVX2; без зависимости от округления FMA. */
FVM_TARGET_AVX2 void avx2(double *real, double *imag, unsigned int length,
    unsigned int half, const double *cosine, const double *sine, bool inverse)
{
    if (half < 4U)
    {
        sse2(real, imag, length, half, cosine, sine, inverse);
        return;
    }
    const __m256d zero = _mm256_setzero_pd();
    for (unsigned int base = 0; base < length; base += 2U * half)
    {
        unsigned int k = 0;
        for (; k + 4U <= half; k += 4U)
        {
            const unsigned int a = base + k, b = a + half;
            const __m256d c = _mm256_loadu_pd(cosine + k);
            __m256d s = _mm256_loadu_pd(sine + k);
            if (!inverse)
            {
                s = _mm256_sub_pd(zero, s);
            }
            const __m256d br = _mm256_loadu_pd(real + b), bi = _mm256_loadu_pd(imag + b);
            const __m256d ar = _mm256_loadu_pd(real + a), ai = _mm256_loadu_pd(imag + a);
            const __m256d r = _mm256_sub_pd(_mm256_mul_pd(br, c), _mm256_mul_pd(bi, s));
            const __m256d im = _mm256_add_pd(_mm256_mul_pd(br, s), _mm256_mul_pd(bi, c));
            _mm256_storeu_pd(real + b, _mm256_sub_pd(ar, r));
            _mm256_storeu_pd(imag + b, _mm256_sub_pd(ai, im));
            _mm256_storeu_pd(real + a, _mm256_add_pd(ar, r));
            _mm256_storeu_pd(imag + a, _mm256_add_pd(ai, im));
        }
        if (k < half)
        {
            scalar(real + base, imag + base, half, k, cosine, sine, inverse);
        }
    }
    _mm256_zeroupper();
}
#endif

#if defined(FVM_COMPUTE_NEON)
/* EN: Two FP64 butterflies using AArch64 Advanced SIMD.
 * RU: Две FP64-бабочки расширения Advanced SIMD AArch64. */
void neon(double *real, double *imag, unsigned int length, unsigned int half,
    const double *cosine, const double *sine, bool inverse)
{
    for (unsigned int base = 0; base < length; base += 2U * half)
    {
        unsigned int k = 0;
        for (; k + 2U <= half; k += 2U)
        {
            const unsigned int a = base + k, b = a + half;
            const float64x2_t c = vld1q_f64(cosine + k);
            float64x2_t s = vld1q_f64(sine + k);
            if (!inverse)
            {
                s = vnegq_f64(s);
            }
            const float64x2_t br = vld1q_f64(real + b), bi = vld1q_f64(imag + b);
            const float64x2_t ar = vld1q_f64(real + a), ai = vld1q_f64(imag + a);
            const float64x2_t r = vsubq_f64(vmulq_f64(br, c), vmulq_f64(bi, s));
            const float64x2_t im = vaddq_f64(vmulq_f64(br, s), vmulq_f64(bi, c));
            vst1q_f64(real + b, vsubq_f64(ar, r));
            vst1q_f64(imag + b, vsubq_f64(ai, im));
            vst1q_f64(real + a, vaddq_f64(ar, r));
            vst1q_f64(imag + a, vaddq_f64(ai, im));
        }
        scalar(real + base, imag + base, half, k, cosine, sine, inverse);
    }
}
#endif
}


/* EN/RU: See compute_acceleration.h / См. compute_acceleration.h. */
void fvm_port_fft_stage(unsigned int backend, double *real, double *imag,
    unsigned int length, unsigned int half, const double *cosine,
    const double *sine, bool inverse)
{
#if defined(FVM_COMPUTE_AVX2)
    if (backend == FVM_ACCELERATION_AVX2)
    {
        avx2(real, imag, length, half, cosine, sine, inverse);
        return;
    }
#endif
#if defined(FVM_COMPUTE_X86)
    if (backend == FVM_ACCELERATION_SSE2)
    {
        sse2(real, imag, length, half, cosine, sine, inverse);
        return;
    }
#endif
#if defined(FVM_COMPUTE_NEON)
    if (backend == FVM_ACCELERATION_NEON)
    {
        neon(real, imag, length, half, cosine, sine, inverse);
        return;
    }
#endif
    (void)backend;
    for (unsigned int base = 0; base < length; base += 2U * half)
    {
        scalar(real + base, imag + base, half, 0, cosine, sine, inverse);
    }
}
