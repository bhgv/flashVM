/* Copyright (c) 2026 bhgv
 * EN: Linux native generation wakeups: no producer mutex and no wake-before-wait race.
 * RU: Linux native generation wakeups: без producer mutex и без wake-before-wait race.
 */
#define _GNU_SOURCE
#include "internal.h"
#include <sys/syscall.h>
#include <linux/futex.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>


/* EN/RU: Publish a generation before kernel wake; caller pins channel storage, no mutex/wait.
 * Опубликовать generation перед kernel wake; storage pinned, без mutex/wait. */
void muxsignalchannel(MuxChannel *channel)
{
    __atomic_add_fetch(&channel->generation, 1, __ATOMIC_RELEASE);
    syscall(SYS_futex, &channel->generation, FUTEX_WAKE_PRIVATE, INT_MAX, NULL, NULL, 0);
}


/* EN/RU: Signal each configured endpoint under the hub lock or an owner ref.
 * Пробудить каждый настроенный endpoint под hub lock либо при удержании owner ref. */
void muxsignal(PhyBidir *hub)
{
    for (unsigned i = 0; i < hub->lanes; ++i)
    {
        muxsignalchannel(&hub->channels[i]);
    }
}


/* EN/RU: Sleep only if generation still matches; relative timeout uses CLOCK_MONOTONIC in futex.
 * 0 wake/race/interruption/timeout, -1 unexpected kernel error; borrowed optional timeout.
 * Ждать только при совпадении generation; relative monotonic timeout; 0 normal/-1 kernel error. */
int muxsleep(MuxChannel *channel, unsigned generation, const struct timespec *timeout)
{
    int status = (int)syscall(SYS_futex, &channel->generation, FUTEX_WAIT_PRIVATE, generation, timeout, NULL, 0);
    return status == 0 || errno == EAGAIN || errno == EINTR || errno == ETIMEDOUT ? 0 : -1;
}


/* EN/RU: See bidir.h. / См. bidir.h. */
int phybidirwaitchange(PhyBidir *hub, unsigned lane, unsigned *generation)
{
    if (!hub || lane >= hub->lanes || !generation)
    {
        return 0;
    }
    unsigned current;
    MuxChannel *channel = &hub->channels[lane];
    while ((current = __atomic_load_n(&channel->generation, __ATOMIC_ACQUIRE)) == *generation)
    {
        if (muxsleep(channel, current, NULL))
        {
            return 0;
        }
    }
    *generation = current;
    return 1;
}
