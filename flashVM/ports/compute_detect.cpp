/* Copyright (c) 2026 bhgv
 * EN: Verify CPU and OS vector-state availability before choosing kernels.
 * RU: Проверить CPU и состояние регистров ОС до выбора ядер.
 */
#include "compute_acceleration.h"
#include "compute_isa.hpp"

#if defined(FVM_COMPUTE_X86) && (defined(__GNUC__) || defined(__clang__))
#include <cpuid.h>
#elif defined(FVM_COMPUTE_X86)
#include <intrin.h>
#endif

#if defined(FVM_COMPUTE_NEON) && (defined(__linux__) || defined(__ANDROID__))
#include <sys/auxv.h>
#include <asm/hwcap.h>
#endif

namespace
{
#if defined(FVM_COMPUTE_AVX2)
/* CPUID leaf 1 flags and required XCR0 state / Флаги CPUID и XCR0. */
const unsigned int SSE2Bit = 1U << 26U; /* EDX SSE2. */
const unsigned int AVXBit = 1U << 28U; /* ECX AVX. */
const unsigned int OSXSAVEBit = 1U << 27U; /* ECX OSXSAVE. */
const unsigned int AVX2Bit = 1U << 5U; /* Leaf 7 EBX AVX2. */
const unsigned int AVXState = 6U; /* XMM plus YMM / XMM и YMM. */


/* EN: Query OS-enabled XMM/YMM only after checking OSXSAVE.
 * RU: Прочитать состояние XMM/YMM ОС только после проверки OSXSAVE. */
unsigned int vector_state()
{
    unsigned int low, high;
    __asm__ volatile ("xgetbv" : "=a"(low), "=d"(high) : "c"(0));
    (void)high;
    return low;
}
#endif
}


/* EN/RU: See compute_acceleration.h / См. compute_acceleration.h. */
unsigned int fvm_port_detect_acceleration()
{
#if defined(FVM_COMPUTE_AVX2)
    unsigned int a, b, c, d;
    const unsigned int maximum = __get_cpuid_max(0, 0);
    if (maximum < 1U || !__get_cpuid(1, &a, &b, &c, &d) || !(d & SSE2Bit))
    {
        return FVM_ACCELERATION_PORTABLE;
    }
    if (maximum >= 7U && (c & AVXBit) && (c & OSXSAVEBit) &&
        (vector_state() & AVXState) == AVXState)
    {
        __cpuid_count(7, 0, a, b, c, d);
        if (b & AVX2Bit)
        {
            return FVM_ACCELERATION_AVX2;
        }
    }
    return FVM_ACCELERATION_SSE2;
#elif defined(FVM_COMPUTE_X86)
    return FVM_ACCELERATION_SSE2;
#elif defined(FVM_COMPUTE_NEON)
#if defined(__linux__) || defined(__ANDROID__)
    if (!(getauxval(AT_HWCAP) & HWCAP_ASIMD))
    {
        return FVM_ACCELERATION_PORTABLE;
    }
#endif
    return FVM_ACCELERATION_NEON;
#else
    return FVM_ACCELERATION_PORTABLE;
#endif
}
