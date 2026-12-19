/* Copyright (c) 2026 bhgv
 * EN: Measure an alternating wheel replay and Linux process peaks at the last visible response.
 * RU: Измерить чередование шагов колеса и пики памяти процессов Linux при последнем видимом ответе.
 */
#include <time.h>
#include <unistd.h>


/* EN: Match the clock used by the Linux player and Python launcher. Fail on missing samples.
 * RU: Читать те же часы, что плеер Linux и Python. Отказ часов прерывает проверку. */
static double installed_clock_ms(void)
{
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
    {
        perror("clock_gettime");
        exit(2);
    }
    return now.tv_sec * 1000.0 + now.tv_nsec / 1000000.0;
}


/* EN: Read the high-water RSS in KiB for one member of the local pair, or zero on failure.
 * RU: Прочитать пик RSS в КиБ одного процесса локальной пары. При отказе вернуть ноль. */
static unsigned long installed_peak(pid_t pid)
{
    char path[80];
    char line[256];
    unsigned long peak = 0;
    snprintf(path, sizeof(path), "/proc/%ld/status", (long)pid);
    FILE *status = fopen(path, "r");
    if (status)
    {
        while (fgets(line, sizeof(line), status))
        {
            if (sscanf(line, "VmHWM: %lu kB", &peak) == 1)
            {
                break;
            }
        }
        fclose(status);
    }
    return peak;
}


/* EN: Count a wheel event only when its requested change in fill area is visible after present.
 * RU: Учитывать шаг колеса только после видимого изменения площади заливки в заданном направлении. */
static int installed_series(int area)
{
    static int initial;     /* Baseline fill area in pixels. */
    static unsigned steps;  /* Acknowledged inputs on the SDL owner. */
    static double sent;     /* Monotonic milliseconds before posting the last wheel event. */
    const double now = installed_clock_ms();
    if (!initial)
    {
        initial = area;
        printf("SVG_FIRST %.3f\n", now);
    }
    else
    {
        if (steps % 2 ? abs(area - initial) > initial / 100 : area <= initial + initial / 12)
        {
            return 0;
        }
        printf("SVG_RESPONSE %.3f %.3f %d\n", now, now - sent, area);
        ++steps;
    }
    if (steps == 32)
    {
        printf("SVG_PEAK_KIB %lu %lu\n", installed_peak(getpid()), installed_peak(getppid()));
        return 1;
    }
    fflush(stdout);
    sent = installed_clock_ms();
    installed_wheel(steps % 2 ? -1 : 1);
    return 0;
}
