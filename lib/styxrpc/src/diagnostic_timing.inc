/* Copyright (c) 2026 bhgv
 * EN: Allocation-free monotonic profiling for owner-serialized counters.
 * RU: Профилирование монотонным временем без выделений в счётчиках владельца.
 */
#include <time.h>


/* EN: Add an unsigned count without wrapping its lifetime total.
 * RU: Добавить число без переполнения счётчика за весь сеанс. */
static void diagnostic_add(uint64_t *total, uint64_t amount)
{
    *total += amount <= UINT64_MAX - *total ? amount : UINT64_MAX - *total;
}


/* EN: Return monotonic nanoseconds, reserving zero for unavailable readings.
 * RU: Вернуть монотонные наносекунды. Ноль означает, что замер недоступен. */
static uint64_t diagnostic_now(void)
{
#ifdef CLOCK_MONOTONIC
    static const uint64_t nanos_per_second = UINT64_C(1000000000); /* Units in timespec seconds. */
    struct timespec point;
    if (!clock_gettime(CLOCK_MONOTONIC, &point) && point.tv_sec >= 0 && point.tv_nsec >= 0 &&
        (uint64_t)point.tv_sec <= (UINT64_MAX - (uint64_t)point.tv_nsec) / nanos_per_second)
    {
        return (uint64_t)point.tv_sec * nanos_per_second + (uint64_t)point.tv_nsec;
    }
#endif
    return 0;
}


/* EN: Add a valid interval from start to the current monotonic timestamp.
 * RU: Добавить допустимый интервал от start до текущей монотонной отметки. */
static void diagnostic_finish(StyxRpcDuration *duration, uint64_t start)
{
    if (start)
    {
        uint64_t end = diagnostic_now();
        if (end >= start)
        {
            uint64_t elapsed = end - start;
            diagnostic_add(&duration->samples, 1);
            diagnostic_add(&duration->total_ns, elapsed);
            if (elapsed > duration->max_ns)
            {
                duration->max_ns = elapsed;
            }
        }
    }
}
