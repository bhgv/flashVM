/* Copyright (c) 2026 bhgv
 * EN: Prefer measured useful SIMD copies; optimized libc is the default.
 * RU: Выбирать SIMD только при измеренной пользе, иначе оптимизированная libc.
 */
#include "compute_acceleration.h"
#include "monotonic_port.h"
#include <cstring>

namespace
{
const unsigned int Trials = 512U; /* Bounded work per size / Ограниченный цикл. */
const unsigned int Offsets = 16U; /* Exercise unaligned positions / Смещения. */
const double Improvement = 0.90; /* Require at least 10% improvement / Запас 10%. */
const double MinElapsed = 0.001; /* Reject too short clock samples, ms / Мин. время. */


/* EN: Time fixed-copy batches through the same disjoint dispatcher.
 * No global state; source/destination remain private to runtime creation.
 * RU: Измерить фиксированные серии через реальный диспетчер копирования.
 * Нет глобального состояния; буферы приватны для создания среды. */
bool measure(unsigned int backend, unsigned char *dst, const unsigned char *src,
    size_t size, double &elapsed)
{
    double begin = 0, end = 0;
    if (!fvm_port_monotonic_ms(&begin))
    {
        return false;
    }
    for (unsigned int i = 0; i < Trials; ++i)
    {
        fvm_port_copy_disjoint(backend, dst + i % Offsets,
            src + (i + 3U) % Offsets, size);
    }
    if (!fvm_port_monotonic_ms(&end) || !(end >= begin + MinElapsed))
    {
        return false;
    }
    elapsed = end - begin;
    return true;
}
}


/* EN/RU: See compute_acceleration.h / См. compute_acceleration.h. */
unsigned int fvm_port_select_copy_backend(unsigned int detected)
{
    if (detected == FVM_ACCELERATION_PORTABLE)
    {
        return detected;
    }
    unsigned char src[FVM_VECTOR_COPY_MAX + Offsets], dst[FVM_VECTOR_COPY_MAX + Offsets];
    std::memset(src, 0x5a, sizeof(src));
    std::memset(dst, 0, sizeof(dst));
    const size_t sizes[] = {FVM_VECTOR_COPY_MIN, 2048U, FVM_VECTOR_COPY_MAX};
    for (unsigned int i = 0; i < sizeof(sizes) / sizeof(sizes[0]); ++i)
    {
        double libc = 0, simd = 0;
        if (!measure(FVM_ACCELERATION_PORTABLE, dst, src, sizes[i], libc) ||
            !measure(detected, dst, src, sizes[i], simd) ||
            !(simd < libc * Improvement))
        {
            return FVM_ACCELERATION_PORTABLE;
        }
        /* EN: Confirm in opposite order to reduce cache/scheduling bias.
         * RU: Повторить в обратном порядке для уменьшения влияния кэша. */
        if (!measure(detected, dst, src, sizes[i], simd) ||
            !measure(FVM_ACCELERATION_PORTABLE, dst, src, sizes[i], libc) ||
            !(simd < libc * Improvement) ||
            std::memcmp(dst + (Trials - 1U) % Offsets,
                src + (Trials + 2U) % Offsets, sizes[i]))
        {
            return FVM_ACCELERATION_PORTABLE;
        }
    }
    return detected;
}
