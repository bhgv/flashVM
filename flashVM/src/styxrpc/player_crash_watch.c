/* Copyright (c) 2026 bhgv
 * EN: Wake the desktop on publication of local diagnostic files, not a timer.
 * RU: Будить IDE при публикации локальных отчётов, а не по таймеру.
 */
#define _POSIX_C_SOURCE 200809L
#include "player_crash_reports.h"
#define IDE_REPORT_NAMES_ONLY
#include "../../../common/debug/ide_report.h"

#ifdef __linux__
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <unistd.h>

static struct
{
    int events; /* Watched directory descriptor. */
    int cancel[2]; /* Stop pipe, never used for periodic wakeups. */
    pthread_t thread; /* Joined before the owner is destroyed. */
    void (*notify)(void *); /* Detached publication callback. */
    void *state; /* Borrowed owner until join. */
    unsigned long revision; /* Atomic publication sequence. */
    int active; /* Set by the owning player. */
    int failed; /* Atomic unexpected watch loss. */
} watch;


/* EN: Ignore acknowledgment and temporary files.
 * RU: Игнорировать отметки просмотра и временные файлы. */
static int report_name(const char *name)
{
    static const char *const names[] = {
        IDE_REPORT_EXIT, IDE_REPORT_NATIVE_FLASH, IDE_REPORT_NATIVE_DIS,
        IDE_REPORT_SYMBOLS_FLASH, IDE_REPORT_SYMBOLS_DIS, IDE_REPORT_FLASH,
        IDE_REPORT_DIS, IDE_REPORT_FLASH_WORKER, IDE_REPORT_THREADS_FLASH, IDE_REPORT_THREADS_DIS
    };
    unsigned i;
    for (i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        if (!strcmp(name, names[i]))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Block on the OS notification and stop descriptors.
 * RU: Блокироваться на уведомлениях ОС и дескрипторе остановки. */
static void *listen_reports(void *unused)
{
    struct pollfd fds[2];
    fds[0].fd = watch.events;
    fds[0].events = POLLIN;
    fds[1].fd = watch.cancel[0];
    fds[1].events = POLLIN;
    (void)unused;
    for (;;)
    {
        union
        {
            struct inotify_event align;
            char bytes[4096];
        } buffer;
        ssize_t size;
        size_t at;
        int changed = 0;
        int ready = poll(fds, 2, -1);
        if (ready < 0 && errno == EINTR)
        {
            continue;
        }
        if (ready > 0 && fds[1].revents)
        {
            return NULL;
        }
        if (ready < 0 || !(fds[0].revents & POLLIN))
        {
            break;
        }
        size = read(watch.events, buffer.bytes, sizeof(buffer.bytes));
        if (size < 0 && (errno == EINTR || errno == EAGAIN))
        {
            continue;
        }
        if (size <= 0)
        {
            break;
        }
        for (at = 0; at + sizeof(struct inotify_event) <= (size_t)size;)
        {
            const struct inotify_event *event = (const struct inotify_event *)(buffer.bytes + at);
            if (event->mask & (IN_IGNORED | IN_DELETE_SELF | IN_MOVE_SELF))
            {
                goto failed;
            }
            if ((event->mask & IN_Q_OVERFLOW) || (event->len && report_name(event->name)))
            {
                changed = 1;
            }
            at += sizeof(*event) + event->len;
        }
        if (changed)
        {
            __atomic_add_fetch(&watch.revision, 1, __ATOMIC_RELEASE);
            watch.notify(watch.state);
        }
    }
failed:
    __atomic_store_n(&watch.failed, 1, __ATOMIC_RELEASE);
    watch.notify(watch.state);
    return NULL;
}


/* EN/RU: Contract in player_crash_reports.h. / Контракт в player_crash_reports.h. */
void fvm_player_crash_watch_start(void (*notify)(void *), void *state)
{
    const char *path = getenv(IDE_REPORT_DIR);
    if (!notify || !path || path[0] != '/' || watch.active)
    {
        return;
    }
    watch.events = inotify_init1(IN_CLOEXEC | IN_NONBLOCK);
    if (watch.events < 0)
    {
        return;
    }
    if (inotify_add_watch(watch.events, path, IN_ONLYDIR | IN_CLOSE_WRITE | IN_MOVED_TO |
        IN_DELETE_SELF | IN_MOVE_SELF) < 0 || pipe(watch.cancel))
    {
        close(watch.events);
        return;
    }
    if (fcntl(watch.cancel[0], F_SETFD, FD_CLOEXEC) < 0 ||
        fcntl(watch.cancel[1], F_SETFD, FD_CLOEXEC) < 0)
    {
        close(watch.cancel[0]);
        close(watch.cancel[1]);
        close(watch.events);
        return;
    }
    watch.notify = notify;
    watch.state = state;
    watch.revision = 0;
    watch.failed = 0;
    if (pthread_create(&watch.thread, NULL, listen_reports, NULL))
    {
        close(watch.cancel[0]);
        close(watch.cancel[1]);
        close(watch.events);
        return;
    }
    watch.active = 1;
}


void fvm_player_crash_watch_stop(void)
{
    if (watch.active)
    {
        char stop = 1;
        ssize_t result;
        do
        {
            result = write(watch.cancel[1], &stop, 1);
        } while (result < 0 && errno == EINTR);
        pthread_join(watch.thread, NULL);
        close(watch.cancel[0]);
        close(watch.cancel[1]);
        close(watch.events);
        watch.active = 0;
    }
}


double fvm_player_crash_watch_revision(void)
{
    if (!watch.active || __atomic_load_n(&watch.failed, __ATOMIC_ACQUIRE))
    {
        return -1;
    }
    return (double)__atomic_load_n(&watch.revision, __ATOMIC_ACQUIRE);
}
#else
void fvm_player_crash_watch_start(void (*notify)(void *), void *state)
{
    (void)notify;
    (void)state;
}

void fvm_player_crash_watch_stop(void)
{
}

double fvm_player_crash_watch_revision(void)
{
    return -1;
}
#endif
