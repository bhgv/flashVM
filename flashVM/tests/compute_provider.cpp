/* Copyright (c) 2026 bhgv
 * EN: Trusted mock adapter exercises admission and complete CPU replay.
 * RU: Доверенная тестовая заглушка проверяет допуск и полное повторение CPU.
 * No physical FFT accelerator or DMA is simulated as evidence of hardware.
 */
#include "flashvm/compute_provider.h"
#include "../src/core/fft_plan.hpp"
#include "../src/core/runtime.hpp"
#include "../src/standard/microphone_spectral.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

namespace
{
#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "compute provider line %d: %s\n", __LINE__, #condition); \
    std::exit(EXIT_FAILURE); } } while (0)
const unsigned int Length = 512U; /* Test FFT length / Размер FFT. */
const size_t Bulk = FVM_COMPUTE_DMA_MIN_BYTES + 17U; /* Above threshold / Выше порога. */


/* EN: Mock host counters and fault injection, owned by test.
 * RU: Счётчики и искусственные ошибки, владельцем является тест. */
struct Host
{
    unsigned int probes; /* Probe calls / Проверки. */
    unsigned int ffts; /* FFT calls / FFT вызовы. */
    unsigned int copies; /* Copy calls / Копии. */
    unsigned int mode; /* 0 correct, 1 refusal, 2 partial-success / Режим. */
    bool deny; /* Probe refusal / Отказ допуска. */
};


/* EN: Host admits only its explicit offered flags.
 * RU: Хост подтверждает только предложенные флаги. */
FVM_Result probe(void *context, unsigned int *bits)
{
    Host &host = *static_cast<Host *>(context);
    ++host.probes;
    if (host.deny)
    {
        *bits = 0;
    }
    return FVM_OK;
}


/* EN: Compute correct reference in mock, or inject partial/failing output.
 * RU: Вычислить эталон либо внести частичный/ошибочный выход. */
FVM_Result mock_fft(void *context, unsigned int length, int inverse,
    const double *real, const double *imag, double *out_r, double *out_i)
{
    Host &host = *static_cast<Host *>(context);
    ++host.ffts;
    if (host.mode)
    {
        out_r[0] = 123456;
        out_i[0] = -654321;
        return host.mode == 1 ? FVM_ERROR : FVM_OK;
    }
    std::memcpy(out_r, real, length * sizeof(double));
    std::memcpy(out_i, imag, length * sizeof(double));
    FVM_FFTPlan plan(FVM_ACCELERATION_PORTABLE);
    return plan.configure(length) && plan.transform(out_r, out_i, inverse != 0) ? FVM_OK : FVM_ERROR;
}


/* EN: CPU fixture only; success must copy all bytes, failure writes a prefix.
 * RU: Только CPU-фикстура; успех копирует всё, ошибка пишет префикс. */
FVM_Result mock_copy(void *context, void *dst, const void *src, size_t size)
{
    Host &host = *static_cast<Host *>(context);
    ++host.copies;
    if (host.mode)
    {
        std::memset(dst, 0x11, size / 2);
        return FVM_ERROR;
    }
    std::memcpy(dst, src, size);
    return FVM_OK;
}


/* EN: Verify device attempt then exact CPU restoration for in-place FFT.
 * RU: Проверить попытку устройства и точный CPU fallback для FFT на месте. */
void fft(FVM_Runtime *runtime, Host &host)
{
    FVM_FFTPlan reference(FVM_ACCELERATION_PORTABLE), accelerated(runtime->acceleration_backend, runtime->compute);
    CHECK(reference.configure(Length) && accelerated.configure(Length));
    double r[Length], i[Length], a[Length], b[Length];
    for (unsigned int mode = 0; mode <= 2U; ++mode)
    {
        host.mode = mode;
        for (unsigned int k = 0; k < Length; ++k)
        {
            r[k] = a[k] = std::sin(k * 0.092);
            i[k] = b[k] = std::cos(k * 0.191);
        }
        const unsigned int before = host.ffts;
        CHECK(reference.transform(r, i, false) && accelerated.transform(a, b, false));
        CHECK(host.ffts == before + 1U);
        for (unsigned int k = 0; k < Length; ++k)
        {
            CHECK(std::fabs(a[k] - r[k]) < 1e-9 && std::fabs(b[k] - i[k]) < 1e-9);
        }
    }
    /* EN: Confirm the actual spectral stream calls the admitted provider.
     * RU: Проверить использование адаптера реальным спектральным потоком. */
    host.mode = 0;
    FVM_MicrophoneSpectral mic(runtime->acceleration_backend, runtime->compute);
    CHECK(mic.configure(11025));
    short samples[Length];
    std::memset(samples, 0, sizeof(samples));
    const unsigned int before = host.ffts;
    mic.process(samples, Length);
    CHECK(host.ffts == before + 8U);
}


/* EN: Verify large synchronous copy, failure replay, overlap bypass and small bypass.
 * RU: Проверить большую копию, повтор при ошибке, обход для перекрытий и малых. */
void copy(FVM_Runtime *runtime, Host &host)
{
    unsigned char *src = new unsigned char[Bulk + 2U];
    unsigned char *dst = new unsigned char[Bulk + 2U];
    for (size_t i = 0; i < Bulk + 2U; ++i)
    {
        src[i] = static_cast<unsigned char>(i * 149U + i / 7U);
    }
    host.mode = 0;
    unsigned int before = host.copies;
    CHECK(fvm_runtime_copy_bytes(runtime, dst + 1, src + 1, Bulk) == FVM_OK);
    CHECK(host.copies == before + 1U && std::memcmp(dst + 1, src + 1, Bulk) == 0);
    host.mode = 1;
    before = host.copies;
    CHECK(fvm_runtime_copy_bytes(runtime, dst, src, Bulk) == FVM_OK);
    CHECK(host.copies == before + 1U && std::memcmp(dst, src, Bulk) == 0);
    before = host.copies;
    CHECK(fvm_runtime_copy_bytes(runtime, dst + 1, dst, Bulk) == FVM_OK);
    CHECK(host.copies == before && std::memcmp(dst + 1, src, Bulk) == 0);
    CHECK(fvm_runtime_copy_bytes(runtime, dst, src, 32) == FVM_OK);
    CHECK(host.copies == before && std::memcmp(dst, src, 32) == 0);
    delete[] dst;
    delete[] src;
}
}


/* EN: Admit honest mock, reject wrong results and denied capability flags.
 * RU: Допустить честную заглушку, отклонить неверные результаты и отказ. */
int main()
{
    FVM_Config config;
    FVM_Runtime *runtime = 0;
    FVM_ComputeProvider provider;
    Host host = {0, 0, 0, 0, false};
    std::memset(&provider, 0, sizeof(provider));
    provider.struct_size = sizeof(provider);
    provider.userdata = &host;
    provider.offered = FVM_COMPUTE_HOST_FFT | FVM_COMPUTE_HOST_DMA;
    provider.probe = probe;
    provider.fft = mock_fft;
    provider.copy = mock_copy;
    CHECK(fvm_config_init(&config) == FVM_OK);
    provider.struct_size = 0;
    CHECK(fvm_runtime_create_with_compute(&config, &provider, &runtime) == FVM_INVALID_ARGUMENT && !runtime);
    provider.struct_size = sizeof(provider);
    CHECK(fvm_runtime_create_with_compute(&config, &provider, &runtime) == FVM_OK);
    unsigned int flags = 0, sizes = 0;
    CHECK(fvm_runtime_compute_info(runtime, &flags, &sizes) == FVM_OK &&
        flags == (FVM_COMPUTE_HOST_FFT | FVM_COMPUTE_HOST_DMA) && sizes == 0xffeU);
    CHECK(host.probes == 1 && host.ffts == 22 && host.copies == 1);
    /* EN: Original table can change; copied callbacks still work.
     * RU: Исходная таблица меняется; копия callback работает. */
    provider.fft = 0;
    provider.copy = 0;
    fft(runtime, host);
    copy(runtime, host);
    CHECK(fvm_runtime_compute_info(runtime, &flags, &flags) == FVM_INVALID_ARGUMENT);
    fvm_runtime_destroy(runtime);
    runtime = 0;
    provider.fft = mock_fft;
    provider.copy = mock_copy;
    host.mode = 2;
    CHECK(fvm_runtime_create_with_compute(&config, &provider, &runtime) == FVM_OK);
    CHECK(fvm_runtime_compute_info(runtime, &flags, &sizes) == FVM_OK &&
        !(flags & (FVM_COMPUTE_HOST_FFT | FVM_COMPUTE_HOST_DMA)));
    fvm_runtime_destroy(runtime);
    runtime = 0;
    host.deny = true;
    const unsigned int before = host.ffts;
    CHECK(fvm_runtime_create_with_compute(&config, &provider, &runtime) == FVM_OK);
    CHECK(fvm_runtime_compute_info(runtime, &flags, &sizes) == FVM_OK &&
        !(flags & (FVM_COMPUTE_HOST_FFT | FVM_COMPUTE_HOST_DMA)) && host.ffts == before);
    fvm_runtime_destroy(runtime);
    runtime = 0;
    CHECK(fvm_runtime_create(&config, &runtime) == FVM_OK);
    CHECK(fvm_runtime_compute_info(runtime, &flags, &sizes) == FVM_OK);
    std::printf("Automatic accelerator flags=%u FFT lengths mask=%u\n", flags, sizes);
    fvm_runtime_destroy(runtime);
    return EXIT_SUCCESS;
}
