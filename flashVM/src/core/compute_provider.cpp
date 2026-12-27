/* Copyright (c) 2026 bhgv
 * EN: Admit hardware adapters only after actual data tests; CPU fallback intact.
 * RU: Допуск аппаратных адаптеров после проверки данных; сохраняется CPU.
 */
#include "compute_provider.hpp"
#include "fft_plan.hpp"
#include "../../ports/compute_opencl.h"
#include <cfloat>
#include <cmath>
#include <cstring>
#include <new>

namespace
{
const unsigned int HostMask = FVM_COMPUTE_HOST_FFT | FVM_COMPUTE_HOST_DMA; /* Host flags / Биты. */
const unsigned int AllFFTLengths = 0xffeU; /* log2 1..11 / Допустимые степени. */
const double Error = 1e-8; /* FFT admission tolerance / Допуск FFT. */


/* EN: Bit for a bounded power-of-two length, zero for invalid lengths.
 * RU: Бит ограниченной степени двойки, ноль при ошибке. */
unsigned int length_bit(unsigned int length)
{
    if (length < 2U || length > FVM_COMPUTE_FFT_MAX || (length & (length - 1U)))
    {
        return 0;
    }
    unsigned int bit = 1;
    while (length > 1)
    {
        bit <<= 1U;
        length >>= 1U;
    }
    return bit;
}


/* EN: Reject nonfinite or uninitialized provider output.
 * RU: Отклонить нечисловой или неполный выход адаптера. */
bool finite(const double *r, const double *im, unsigned int length)
{
    for (unsigned int i = 0; i < length; ++i)
    {
        if (!(r[i] > -DBL_MAX && r[i] < DBL_MAX &&
            im[i] > -DBL_MAX && im[i] < DBL_MAX))
        {
            return false;
        }
    }
    return true;
}


/* EN: Poison output so an adapter cannot succeed with an untouched suffix.
 * RU: Заполнить выход маркером, чтобы отказать неполному результату. */
void poison(double *r, double *im, unsigned int length)
{
    for (unsigned int i = 0; i < length; ++i)
    {
        r[i] = DBL_MAX;
        im[i] = -DBL_MAX;
    }
}


/* EN: Test an adapter against a CPU reference, comparing all complex bins.
 * RU: Сверить адаптер с CPU-эталоном по всем комплексным бинам. */
struct ProbeData
{
    double real[FVM_COMPUTE_FFT_MAX]; /* Immutable input / Вход. */
    double imag[FVM_COMPUTE_FFT_MAX]; /* Immutable input / Вход. */
    double expected_r[FVM_COMPUTE_FFT_MAX]; /* CPU result / Эталон. */
    double expected_i[FVM_COMPUTE_FFT_MAX]; /* CPU result / Эталон. */
    double actual_r[FVM_COMPUTE_FFT_MAX]; /* Adapter output / Выход. */
    double actual_i[FVM_COMPUTE_FFT_MAX]; /* Adapter output / Выход. */
    FVM_FFTPlan plan; /* CPU reference / План CPU. */

    /* EN: Make baseline plan, not the accelerator being tested.
     * RU: Создать CPU план, не тестируемый ускоритель. */
    explicit ProbeData(unsigned int cpu) : plan(cpu) {}
};


/* EN: Validate a candidate for both forward and inverse on each length.
 * RU: Проверить кандидата для прямого и обратного FFT каждой длины. */
unsigned int test_fft(FVM_ComputeState &state, bool host, unsigned int cpu,
    unsigned int requested)
{
    ProbeData *test = new (std::nothrow) ProbeData(cpu);
    if (!test)
    {
        return 0;
    }
    unsigned int admitted = 0;
    for (unsigned int n = 2; n <= FVM_COMPUTE_FFT_MAX; n *= 2U)
    {
        const unsigned int bit = length_bit(n);
        if (!(requested & bit) || !test->plan.configure(n))
        {
            continue;
        }
        bool good = true;
        for (int inverse = 0; inverse <= 1; ++inverse)
        {
            for (unsigned int i = 0; i < n; ++i)
            {
                test->real[i] = std::sin(i * 0.317) + 0.125 * std::cos(i * 1.77);
                test->imag[i] = std::cos(i * 0.115) - 0.25 * std::sin(i * 0.573);
            }
            const size_t bytes = n * sizeof(double);
            std::memcpy(test->expected_r, test->real, bytes);
            std::memcpy(test->expected_i, test->imag, bytes);
            test->plan.transform(test->expected_r, test->expected_i, inverse != 0);
            poison(test->actual_r, test->actual_i, n);
            FVM_Result result = host ? state.provider.fft(state.provider.userdata, n, inverse,
                test->real, test->imag, test->actual_r, test->actual_i) :
                fvm_opencl_compute_fft(state.opencl, n, inverse,
                    test->real, test->imag, test->actual_r, test->actual_i);
            if (result != FVM_OK || !finite(test->actual_r, test->actual_i, n))
            {
                good = false;
                break;
            }
            for (unsigned int i = 0; i < n; ++i)
            {
                if (test->real[i] != std::sin(i * 0.317) + 0.125 * std::cos(i * 1.77) ||
                    test->imag[i] != std::cos(i * 0.115) - 0.25 * std::sin(i * 0.573) ||
                    !(std::fabs(test->actual_r[i] - test->expected_r[i]) <= Error * (1 + std::fabs(test->expected_r[i]))) ||
                    !(std::fabs(test->actual_i[i] - test->expected_i[i]) <= Error * (1 + std::fabs(test->expected_i[i]))))
                {
                    good = false;
                    break;
                }
            }
        }
        if (good)
        {
            admitted |= bit;
        }
    }
    delete test;
    return admitted;
}


/* EN: Verify exact mapped transfer of private heap memory before admitting DMA.
 * RU: Сверить точный перенос приватной памяти до допуска DMA. */
bool test_copy(const FVM_ComputeProvider &provider, size_t size)
{
    unsigned char *src = new (std::nothrow) unsigned char[size + 3U];
    unsigned char *dst = new (std::nothrow) unsigned char[size + 3U];
    if (!src || !dst)
    {
        delete[] src;
        delete[] dst;
        return false;
    }
    std::memset(dst, 0x7d, size + 3U);
    for (size_t i = 0; i < size + 3U; ++i)
    {
        src[i] = static_cast<unsigned char>(i * 193U + i / 23U);
    }
    bool ok = provider.copy(provider.userdata, dst + 1U, src + 2U, size) == FVM_OK &&
        std::memcmp(dst + 1U, src + 2U, size) == 0 &&
        dst[0] == 0x7d && dst[size + 1U] == 0x7d && dst[size + 2U] == 0x7d;
    for (size_t i = 0; ok && i < size + 3U; ++i)
    {
        ok = src[i] == static_cast<unsigned char>(i * 193U + i / 23U);
    }
    delete[] dst;
    delete[] src;
    return ok;
}
}


/* EN/RU: See compute_provider.hpp / См. compute_provider.hpp. */
bool fvm_compute_provider_valid(const FVM_ComputeProvider *provider)
{
    return !provider || (provider->struct_size == sizeof(FVM_ComputeProvider) &&
        provider->offered && !(provider->offered & ~HostMask) && provider->probe &&
        (!(provider->offered & FVM_COMPUTE_HOST_FFT) || provider->fft) &&
        (!(provider->offered & FVM_COMPUTE_HOST_DMA) ||
            (provider->copy && provider->min_copy_bytes <= FVM_COMPUTE_DMA_MAX_PROBE_BYTES)));
}


/* EN/RU: See compute_provider.hpp / См. compute_provider.hpp. */
FVM_ComputeState *fvm_compute_start(const FVM_ComputeProvider *provider, unsigned int cpu_backend)
{
    FVM_ComputeState *state = new (std::nothrow) FVM_ComputeState;
    if (!state)
    {
        return 0;
    }
    std::memset(state, 0, sizeof(*state));
    if (provider)
    {
        state->provider = *provider;
        unsigned int bits = provider->offered;
        if (provider->probe(provider->userdata, &bits) == FVM_OK && !(bits & ~provider->offered))
        {
            if (bits & FVM_COMPUTE_HOST_FFT)
            {
                state->host_lengths = test_fft(*state, true, cpu_backend, AllFFTLengths);
                if (state->host_lengths)
                {
                    state->capabilities |= FVM_COMPUTE_HOST_FFT;
                }
            }
            if (bits & FVM_COMPUTE_HOST_DMA)
            {
                state->min_copy = provider->min_copy_bytes > FVM_COMPUTE_DMA_MIN_BYTES ?
                    provider->min_copy_bytes : FVM_COMPUTE_DMA_MIN_BYTES;
                if (test_copy(*provider, state->min_copy))
                {
                    state->capabilities |= FVM_COMPUTE_HOST_DMA;
                }
            }
        }
    }
    if (state->host_lengths != AllFFTLengths)
    {
        state->opencl = fvm_opencl_compute_start();
        if (state->opencl)
        {
            state->opencl_lengths = test_fft(*state, false, cpu_backend, AllFFTLengths & ~state->host_lengths);
            if (state->opencl_lengths)
            {
                state->capabilities |= FVM_COMPUTE_OPENCL_FFT;
            }
            else
            {
                fvm_opencl_compute_stop(state->opencl);
                state->opencl = 0;
            }
        }
    }
    state->fft_lengths = state->host_lengths | state->opencl_lengths;
    if (!state->capabilities)
    {
        delete state;
        return 0;
    }
    return state;
}


/* EN/RU: See compute_provider.hpp / См. compute_provider.hpp. */
void fvm_compute_stop(FVM_ComputeState *state)
{
    if (state)
    {
        fvm_opencl_compute_stop(state->opencl);
        delete state;
    }
}


/* EN/RU: See compute_provider.hpp / См. compute_provider.hpp. */
bool fvm_compute_can_fft(const FVM_ComputeState *state, unsigned int length)
{
    return state && (state->fft_lengths & length_bit(length));
}


/* EN/RU: See compute_provider.hpp / См. compute_provider.hpp. */
bool fvm_compute_fft(const FVM_ComputeState *state, unsigned int length, bool inverse,
    const double *real, const double *imag, double *out_real, double *out_imag)
{
    if (!state)
    {
        return false;
    }
    const unsigned int bit = length_bit(length);
    poison(out_real, out_imag, length);
    if ((state->host_lengths & bit) && state->provider.fft(state->provider.userdata,
        length, inverse ? 1 : 0, real, imag, out_real, out_imag) == FVM_OK &&
        finite(out_real, out_imag, length))
    {
        return true;
    }
    if (state->opencl_lengths & bit)
    {
        poison(out_real, out_imag, length);
        return fvm_opencl_compute_fft(state->opencl, length, inverse ? 1 : 0,
            real, imag, out_real, out_imag) == FVM_OK && finite(out_real, out_imag, length);
    }
    return false;
}


/* EN/RU: See compute_provider.hpp / См. compute_provider.hpp. */
bool fvm_compute_copy(const FVM_ComputeState *state, void *destination,
    const void *source, size_t size)
{
    return state && (state->capabilities & FVM_COMPUTE_HOST_DMA) && size >= state->min_copy &&
        state->provider.copy(state->provider.userdata, destination, source, size) == FVM_OK;
}
