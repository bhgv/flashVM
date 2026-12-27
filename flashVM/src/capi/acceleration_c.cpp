/* Copyright (c) 2026 bhgv
 * EN: Read immutable runtime CPU selection and perform safe byte movement.
 * RU: Чтение выбора CPU среды и безопасное перемещение байтов.
 */
#include "flashvm/acceleration.h"
#include "../core/runtime.hpp"
#include "../core/compute_provider.hpp"
#include "../../ports/compute_acceleration.h"
#include <cstring>
#include <stdint.h>


/* EN/RU: See flashvm/acceleration.h / См. flashvm/acceleration.h. */
extern "C" FVM_Result fvm_runtime_acceleration(const FVM_Runtime *runtime, unsigned int *backend)
{
    if (!runtime || !backend)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *backend = runtime->acceleration_backend;
    return FVM_OK;
}


/* EN/RU: See flashvm/acceleration.h / См. flashvm/acceleration.h. */
extern "C" FVM_Result fvm_runtime_copy_backend(const FVM_Runtime *runtime, unsigned int *backend)
{
    if (!runtime || !backend)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *backend = runtime->copy_backend;
    return FVM_OK;
}


/* EN/RU: See flashvm/acceleration.h / См. flashvm/acceleration.h. */
extern "C" FVM_Result fvm_runtime_copy_bytes(const FVM_Runtime *runtime, void *destination,
    const void *source, size_t size)
{
    if (!runtime || (size && (!destination || !source)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!size || destination == source)
    {
        return FVM_OK;
    }
    const uintptr_t dst = reinterpret_cast<uintptr_t>(destination);
    const uintptr_t src = reinterpret_cast<uintptr_t>(source);
    /* EN: Compare address distances, avoiding overflow of end addresses.
     * RU: Сравнить расстояния адресов без переполнения концов диапазонов. */
    const bool overlaps = dst < src ? src - dst < size : dst - src < size;
    if (overlaps)
    {
        std::memmove(destination, source, size);
    }
    else if (!fvm_compute_copy(runtime->compute, destination, source, size))
    {
        fvm_port_copy_disjoint(runtime->copy_backend, destination, source, size);
    }
    return FVM_OK;
}

/* EN/RU: See flashvm/compute_provider.h / См. flashvm/compute_provider.h. */
extern "C" FVM_Result fvm_runtime_compute_info(const FVM_Runtime *runtime,
    unsigned int *capabilities, unsigned int *fft_lengths)
{
    if (!runtime || !capabilities || !fft_lengths || capabilities == fft_lengths)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *capabilities = runtime->compute ? runtime->compute->capabilities : 0U;
    *fft_lengths = runtime->compute ? runtime->compute->fft_lengths : 0U;
    return FVM_OK;
}
