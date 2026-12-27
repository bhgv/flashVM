/* Copyright (c) 2026 bhgv
 * EN: Compare selected hardware kernels against independent DFT, scalar and libc.
 * RU: Сравнить аппаратные ядра с независимым DFT, scalar и libc.
 */
#include "../src/core/fft_plan.hpp"
#include "flashvm/acceleration.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

namespace
{
#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "compute acceleration line %d: %s\n", __LINE__, #condition); \
    std::exit(EXIT_FAILURE); } } while (0)
const double Circle = 6.283185307179586476925286766559; /* 2*pi / Полный оборот. */
const size_t Bytes = 20000U; /* Includes unaligned bulk and large libc path / Ёмкость. */


/* EN: Return reproducible complex input, including varying non-bin signals.
 * RU: Воспроизводимый комплексный сигнал, включая дробные бины. */
void input(double *real, double *imag, unsigned int length)
{
    for (unsigned int i = 0; i < length; ++i)
    {
        real[i] = std::sin(i * 0.317) + 0.2 * std::cos(i * 1.77);
        imag[i] = std::cos(i * 0.115) - 0.1 * std::sin(i * 0.573);
    }
}


/* EN: Check an independent O(N^2) direct DFT for small and selected larger bins.
 * RU: Независимый DFT O(N^2) для малых FFT и выбранных больших бинов. */
void direct(const double *real, const double *imag, unsigned int length,
    unsigned int bin, double expect_real, double expect_imag)
{
    double r = 0, im = 0;
    for (unsigned int i = 0; i < length; ++i)
    {
        const double a = -Circle * bin * i / length;
        r += real[i] * std::cos(a) - imag[i] * std::sin(a);
        im += real[i] * std::sin(a) + imag[i] * std::cos(a);
    }
    CHECK(std::fabs(r - expect_real) < 1e-8 && std::fabs(im - expect_imag) < 1e-8);
}


/* EN: Verify every power of two, round-trip and exact scalar agreement tolerance.
 * RU: Проверить все степени двойки, обратное FFT и согласие со scalar. */
void fft(unsigned int backend)
{
    FVM_FFTPlan scalar(FVM_ACCELERATION_PORTABLE), selected(backend);
    double r[FVM_FFT_MAX_LENGTH], im[FVM_FFT_MAX_LENGTH];
    double a[FVM_FFT_MAX_LENGTH], b[FVM_FFT_MAX_LENGTH];
    double original_r[FVM_FFT_MAX_LENGTH], original_i[FVM_FFT_MAX_LENGTH];
    CHECK(!selected.configure(0) && !selected.configure(3));
    CHECK(!selected.transform(r, im, false));
    for (unsigned int length = 2; length <= FVM_FFT_MAX_LENGTH; length *= 2U)
    {
        input(original_r, original_i, length);
        const size_t size = length * sizeof(double);
        std::memcpy(r, original_r, size);
        std::memcpy(im, original_i, size);
        std::memcpy(a, original_r, size);
        std::memcpy(b, original_i, size);
        CHECK(scalar.configure(length) && selected.configure(length));
        CHECK(!selected.configure(length + 1U) && !selected.transform(r, r, false));
        CHECK(scalar.transform(r, im, false) && selected.transform(a, b, false));
        for (unsigned int j = 0; j < length; ++j)
        {
            CHECK(std::fabs(a[j] - r[j]) < 1e-9 && std::fabs(b[j] - im[j]) < 1e-9);
            if (length <= 64U || j % 137U == 0)
            {
                direct(original_r, original_i, length, j, a[j], b[j]);
            }
        }
        CHECK(selected.transform(a, b, true));
        for (unsigned int j = 0; j < length; ++j)
        {
            CHECK(std::fabs(a[j] - original_r[j]) < 1e-10);
            CHECK(std::fabs(b[j] - original_i[j]) < 1e-10);
        }
    }
}


/* EN: Exercise same-buffer overlaps in both directions, unaligned disjoint
 * buffers, vector boundaries, zero, null and large libc copy; compare all bytes.
 * RU: Проверить перекрытие в обе стороны, смещение, границы векторов,
 * нулевые/null и большие копии libc; сверить весь буфер. */
void copy(FVM_Runtime *runtime, unsigned int backend)
{
    const size_t sizes[] = {0, 1, 15, 16, 17, 31, 32, 33, 255, 256, 257,
        511, 512, 513, 8191, 8192, 8193, 9000};
    unsigned char src[Bytes], got[Bytes], expected[Bytes];
    for (size_t i = 0; i < Bytes; ++i)
    {
        src[i] = static_cast<unsigned char>(i * 131U + i / 7U);
    }
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i)
    {
        for (size_t alignment = 0; alignment < 33; ++alignment)
        {
            std::memset(got, 0x75, Bytes);
            std::memset(expected, 0x75, Bytes);
            std::memmove(expected + alignment + 1U, src + 33U - alignment, sizes[i]);
            CHECK(fvm_runtime_copy_bytes(runtime, got + alignment + 1U,
                src + 33U - alignment, sizes[i]) == FVM_OK);
            CHECK(std::memcmp(expected, got, Bytes) == 0);
            std::memset(got, 0x75, Bytes);
            fvm_port_copy_disjoint(backend, got + alignment + 1U,
                src + 33U - alignment, sizes[i]);
            CHECK(std::memcmp(expected, got, Bytes) == 0);
        }
        std::memcpy(got, src, Bytes);
        std::memcpy(expected, src, Bytes);
        std::memmove(expected + 3, expected + 1, sizes[i]);
        CHECK(fvm_runtime_copy_bytes(runtime, got + 3, got + 1, sizes[i]) == FVM_OK);
        std::memmove(expected + 1, expected + 5, sizes[i]);
        CHECK(fvm_runtime_copy_bytes(runtime, got + 1, got + 5, sizes[i]) == FVM_OK);
        CHECK(std::memcmp(expected, got, Bytes) == 0);
    }
    CHECK(fvm_runtime_copy_bytes(runtime, 0, 0, 0) == FVM_OK);
    CHECK(fvm_runtime_copy_bytes(runtime, got, 0, 1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_runtime_copy_bytes(runtime, 0, src, 1) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_runtime_copy_bytes(runtime, got, got, Bytes) == FVM_OK);
    CHECK(fvm_runtime_copy_bytes(0, got, src, 1) == FVM_INVALID_ARGUMENT);
}
}


/* EN: Probe once at runtime creation; exercise baseline and admitted CPU paths.
 * RU: Проверить выбор при создании среды, baseline и допустимые CPU-пути. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    unsigned int backend = 255U;
    CHECK(fvm_config_init(&config) == FVM_OK);
    CHECK(fvm_runtime_acceleration(0, &backend) == FVM_INVALID_ARGUMENT && backend == 255U);
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_runtime_acceleration(runtime, 0) == FVM_INVALID_ARGUMENT);
    CHECK(fvm_runtime_acceleration(runtime, &backend) == FVM_OK);
    CHECK(backend == fvm_port_detect_acceleration() && backend <= FVM_ACCELERATION_NEON);
    unsigned int copy_backend = 99;
    CHECK(fvm_runtime_copy_backend(runtime, &copy_backend) == FVM_OK &&
        (copy_backend == FVM_ACCELERATION_PORTABLE || copy_backend == backend));
    CHECK(fvm_runtime_copy_backend(0, &copy_backend) == FVM_INVALID_ARGUMENT);
    std::printf("Startup FFT CPU backend=%u copy backend=%u\n", backend, copy_backend);
    fft(FVM_ACCELERATION_PORTABLE);
    if (backend == FVM_ACCELERATION_AVX2)
    {
        fft(FVM_ACCELERATION_SSE2);
    }
    fft(backend);
    copy(runtime, backend);
    if (backend == FVM_ACCELERATION_AVX2)
    {
        copy(runtime, FVM_ACCELERATION_SSE2);
    }
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}
