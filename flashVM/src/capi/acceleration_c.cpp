/* Copyright (c) 2026 bhgv
 * EN: Read immutable runtime CPU selection and perform safe byte movement.
 * RU: Чтение выбора CPU среды и безопасное перемещение байтов.
 */
#include "flashvm/acceleration.h"
#include "../core/runtime.hpp"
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
    else
    {
        fvm_port_copy_disjoint(runtime->copy_backend, destination, source, size);
    }
    return FVM_OK;
}
