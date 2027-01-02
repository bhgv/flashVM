/* Copyright (c) 2027 bhgv
 * EN: One monotonic deadline for a nonblocking debugger frame.
 * RU: Единый монотонный срок неблокирующего кадра отладчика.
 */
#ifndef DVM_DEBUG_IO_DEADLINE_H
#define DVM_DEBUG_IO_DEADLINE_H

#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <time.h>

#define DVM_DEBUG_IO_LIMIT_MS 100

/* EN: Start a new bounded read or reply, not a series of timer ticks.
 * RU: Начать ограниченное чтение/ответ, а не серию тактов таймера. */
static inline int dvm_debug_io_begin(struct timespec *deadline)
{
    if (clock_gettime(CLOCK_MONOTONIC, deadline))
    {
        return 0;
    }
    deadline->tv_nsec += DVM_DEBUG_IO_LIMIT_MS * 1000000L;
    if (deadline->tv_nsec >= 1000000000L)
    {
        ++deadline->tv_sec;
        deadline->tv_nsec -= 1000000000L;
    }
    return 1;
}


/* EN: Wait for readiness or shutdown using the remaining whole-frame budget.
 * A signal or partial IO does not replenish the budget. The stop descriptor
 * is sticky until the supervisor has joined, so never consume its event.
 * RU: Ждать готовности либо остановки в оставшемся бюджете всего кадра.
 * Сигнал и частичный ввод/вывод не обновляют бюджет. Событие остановки
 * сохраняется до join супервизора; не потреблять его здесь. */
static inline int dvm_debug_io_wait(int fd, short events, int stop_fd,
                                    const struct timespec *deadline)
{
    struct pollfd waits[2] = {{fd, events, 0}, {stop_fd, POLLIN, 0}};
    for (;;)
    {
        struct timespec now;
        if (clock_gettime(CLOCK_MONOTONIC, &now))
        {
            return 0;
        }
        int64_t nanos = ((int64_t)deadline->tv_sec - now.tv_sec) * 1000000000 +
                        deadline->tv_nsec - now.tv_nsec;
        if (nanos <= 0)
        {
            return 0;
        }
        /* The deadline is at most 100 ms away. Round up to avoid premature timeout. */
        int ready = poll(waits, 2, (int)((nanos + 999999) / 1000000));
        if (ready < 0 && errno == EINTR)
        {
            continue;
        }
        return ready > 0 && !waits[1].revents &&
            (waits[0].revents & (events | (events == POLLIN ? POLLHUP : 0))) &&
            !(waits[0].revents & (POLLERR | POLLNVAL));
    }
}

#endif
