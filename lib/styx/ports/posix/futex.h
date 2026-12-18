/* Copyright (c) 2026 bhgv
 * EN: Keep the native futex timeout layout independent of libc's time_t width.
 * RU: Сохранить формат тайм-аута futex при любой ширине time_t в libc.
 */
#ifndef STYX_POSIX_FUTEX_H
#define STYX_POSIX_FUTEX_H

#include <errno.h>
#include <limits.h>
#include <linux/futex.h>
#include <stdint.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>


/* EN: Borrow word and optional relative timeout for one futex operation with value.
 * Return the kernel result and preserve errno on failure. Wake operations pass NULL.
 * RU: Заимствовать word и необязательный относительный timeout для операции futex с value.
 * Вернуть результат ядра и сохранить errno при ошибке. Для wake передаётся NULL. */
static inline int styx_linux_futex(unsigned *word, int operation, unsigned value, const struct timespec *timeout)
{
#if defined(SYS_futex_time64)
    const int64_t seconds = timeout ? timeout->tv_sec : 0;
    const int64_t nanoseconds = timeout ? timeout->tv_nsec : 0;
    const int64_t wide[] = {seconds, nanoseconds};
    const int result = (int)syscall(SYS_futex_time64, word, operation, value, timeout ? wide : NULL, NULL, 0);
#if defined(SYS_futex)
    if (result == -1 && errno == ENOSYS)
    {
        /* EN: Old 32-bit kernels expect a pair of native long values.
         * RU: Старые 32-битные ядра ожидают пару значений long. */
        if (seconds < LONG_MIN || seconds > LONG_MAX)
        {
            errno = EOVERFLOW;
            return -1;
        }
        const long narrow[] = {(long)seconds, (long)nanoseconds};
        return (int)syscall(SYS_futex, word, operation, value, timeout ? narrow : NULL, NULL, 0);
    }
#endif
    return result;
#else
    return (int)syscall(SYS_futex, word, operation, value, timeout, NULL, 0);
#endif
}

#endif
