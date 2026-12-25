/* Copyright (c) 2026 bhgv
 * EN: Platform atomics for a zero-initialized, one-way cancellation flag.
 * RU: Платформенные атомарные операции для обнулённого флага отмены.
 */
#ifndef FVM_PORT_STOP_FLAG_H
#define FVM_PORT_STOP_FLAG_H

#if defined(_MSC_VER)
#include <intrin.h>
typedef volatile long FVM_PortStopFlag; /* Naturally aligned Windows 32-bit interlocked operand. */
#else
typedef int FVM_PortStopFlag; /* Compiler atomic builtins on the existing GCC/Clang ports. */
#endif


/* EN: Acquire-read live flag without a mutex; zero means not cancelled.
 * Caller owns its storage throughout the read and initializes it before publication.
 * RU: Атомарно прочитать живой flag без мьютекса; ноль означает отсутствие отмены.
 * Вызывающий сохраняет память флага и обнуляет её до публикации. */
static int fvm_port_stop_flag_read(FVM_PortStopFlag *flag)
{
#if defined(_MSC_VER)
    return _InterlockedCompareExchange(flag, 0L, 0L) != 0;
#else
    return __atomic_load_n(flag, __ATOMIC_ACQUIRE) != 0;
#endif
}


/* EN: Release-publish cancellation to live flag, without a mutex. Idempotent.
 * The platform's stronger interlocked ordering is also valid.
 * RU: Опубликовать отмену в живой flag без мьютекса. Повторный вызов безопасен.
 * Более строгий порядок платформенной interlocked-операции также допустим. */
static void fvm_port_stop_flag_set(FVM_PortStopFlag *flag)
{
#if defined(_MSC_VER)
    _InterlockedExchange(flag, 1L);
#else
    __atomic_store_n(flag, 1, __ATOMIC_RELEASE);
#endif
}
#endif
