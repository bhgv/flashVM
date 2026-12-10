/* Copyright (c) 2026 bhgv
 * EN: Capture fatal native frames and independent thread snapshots for DesktopIDE.
 * RU: Снимать аварийные нативные кадры и независимые снимки потоков DesktopIDE.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE /* Linux register context and directional queued thread signals. */
#endif
#include "ide_native_report.h"

#if defined(__linux__) && (defined(__x86_64__) || defined(__aarch64__))
#define IDE_REPORT_PATH_ONLY /* Native paths use direct fd writes. */
#include "ide_report.h"
#include "ide_native_identity.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <link.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stddef.h>
#include <sys/syscall.h>
#include <ucontext.h>

static const char *host_name;                 /* Static process name, published before handlers. */
static int fatal_fd = -1;                    /* Pre-opened private file for the fatal path. */
static char fatal_path[IDE_REPORT_PATH];     /* Final fatal report filename. */
static char scratch_path[IDE_REPORT_PATH];   /* Private staged file, removed on normal exit. */
static unsigned fatal_started;              /* Lock-free one-shot across faulting threads. */
static const int fatal_signals[] = {SIGSEGV, SIGABRT}; /* Fatal signals this host records directly. */
static struct sigaction previous[sizeof(fatal_signals) / sizeof(*fatal_signals)]; /* Previous dispositions. */

#include "ide_native_frames.inc"
#include "ide_native_text.inc"
#include "ide_native_threads.inc"


/* EN/RU: See ide_native_report.h. / См. ide_native_report.h. */
void ide_native_report_fault(int number, const void *context)
{
    const int saved = errno;
    if (fatal_fd >= 0 && context && !__atomic_exchange_n(&fatal_started, 1, __ATOMIC_RELAXED))
    {
        NativeSample sample;
        NativeText report;
        struct timespec now = {0};
        sample_thread(&sample, context);
        report.size = 0;
        append_text(&report, host_name);
        append_text(&report, ": native crash, signal ");
        append_number(&report, (uintptr_t)number, 10);
        clock_gettime(CLOCK_REALTIME, &now);
        append_text(&report, "\nReport time (Unix) ");
        append_number(&report, (uintptr_t)now.tv_sec, 10);
        append_text(&report, ".");
        append_number(&report, (uintptr_t)now.tv_nsec, 10);
        append_text(&report, "\nProcess ");
        append_number(&report, (uintptr_t)getpid(), 10);
        append_text(&report, "\n");
        append_sample(&report, &sample, IDE_NATIVE_FRAMES);
        if (write(fatal_fd, report.bytes, report.size) == (ssize_t)report.size)
        {
            (void)rename(scratch_path, fatal_path);
        }
    }
    errno = saved;
}


/* EN: Save the real interrupted stack, then restore and redeliver the fatal signal.
 * RU: Сохранить прерванный стек, вернуть прежний обработчик и повторить сигнал. */
static void fatal_signal(int number, siginfo_t *info, void *context)
{
    size_t i;
    ide_native_report_fault(number, context);
    for (i = 0; i < sizeof(fatal_signals) / sizeof(*fatal_signals); ++i)
    {
        if (number == fatal_signals[i])
        {
            struct sigaction old = previous[i];
            if (old.sa_handler == SIG_IGN && info && info->si_code > 0)
            {
                old.sa_handler = SIG_DFL;
            }
            sigaction(number, &old, NULL);
            raise(number);
            return;
        }
    }
}


/* EN: Remove the unpublished file at normal host exit.
 * RU: Удалить неопубликованный файл при штатном выходе процесса. */
static void remove_staged_report(void)
{
    unlink(scratch_path);
}


/* EN/RU: See ide_native_report.h. / См. ide_native_report.h. */
void ide_native_report_start(const char *name, const char *fault_slot, const char *threads_slot)
{
    struct sigaction action = {0};
    size_t i;
    ssize_t size;
    if (host_name || !ide_report_path(fatal_path, fault_slot) ||
        !ide_report_path(scratch_path, ".native.XXXXXX"))
    {
        return;
    }
    host_name = name;
    size = readlink("/proc/self/exe", executable, sizeof(executable) - 1);
    if (size >= 0)
    {
        executable[size] = 0;
    }
    dl_iterate_phdr(copy_module, NULL);
    memory_fd = open("/proc/self/mem", O_RDONLY | O_CLOEXEC);
    fatal_fd = mkostemp(scratch_path, O_CLOEXEC);
    if (fatal_fd >= 0)
    {
        atexit(remove_staged_report);
        sigemptyset(&action.sa_mask);
        action.sa_sigaction = fatal_signal;
        action.sa_flags = SA_SIGINFO | SA_ONSTACK;
        for (i = 0; i < sizeof(fatal_signals) / sizeof(*fatal_signals); ++i)
        {
            sigaction(fatal_signals[i], &action, &previous[i]);
        }
    }
    start_threads(threads_slot);
}
#else
/* EN/RU: No-op on other hosts. / На остальных платформах ничего не делать. */
void ide_native_report_start(const char *name, const char *fault_slot, const char *threads_slot)
{
    (void)name;
    (void)fault_slot;
    (void)threads_slot;
}


/* EN/RU: No-op on other hosts. / На остальных платформах ничего не делать. */
void ide_native_report_fault(int number, const void *context)
{
    (void)number;
    (void)context;
}
#endif
