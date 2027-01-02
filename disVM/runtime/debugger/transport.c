/* Copyright (c) 2026 bhgv
 * EN: Independent bounded local socket control, with source reentry gates.
 * RU: Независимое bounded local socket управление с source reentry gates.
 */
#define _GNU_SOURCE
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "internal.h"
#include "io_deadline.h"
#include "mounted_reload.h"
#include <sys/socket.h>
#include <sys/eventfd.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <poll.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>


/* EN/RU: See internal.h. / См. internal.h. */
int dvm_debug_transport_open_wake(void)
{
    int fd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    if (fd >= 0 && fd < 3)
    {
        int copy = fcntl(fd, F_DUPFD_CLOEXEC, 3);
        close(fd);
        fd = copy;
    }
    if (fd < 0)
    {
        return 0;
    }
    dvm_debug_service.reload_wake = fvm_port_sync_create();
    if (!dvm_debug_service.reload_wake)
    {
        close(fd);
        return 0;
    }
    dvm_debug_service.stop_fd = fd;
    return 1;
}


/* EN/RU: See internal.h. / См. internal.h. */
void dvm_debug_transport_close_wake(void)
{
    if (dvm_debug_service.reload_wake)
    {
        fvm_port_sync_destroy(dvm_debug_service.reload_wake);
        dvm_debug_service.reload_wake = NULL;
    }
    if (dvm_debug_service.stop_fd)
    {
        close(dvm_debug_service.stop_fd);
        dvm_debug_service.stop_fd = 0;
    }
}


/* EN/RU: See internal.h. / См. internal.h. */
void dvm_debug_reload_notice(void)
{
    FVM_PortSync *wake = dvm_debug_service.reload_wake;
    if (wake)
    {
        fvm_port_sync_lock(wake);
        ++dvm_debug_service.reload_revision;
        fvm_port_sync_signal_all(wake);
        fvm_port_sync_unlock(wake);
    }
}


/* EN/RU: See internal.h. / См. internal.h. */
int dvm_debug_transport_wait(int fd)
{
    struct pollfd waits[2] = {{fd, POLLIN, 0}, {dvm_debug_service.stop_fd, POLLIN, 0}};
    int ready;
    do
    {
        ready = poll(waits, 2, -1);
    } while (ready < 0 && errno == EINTR &&
        !__atomic_load_n(&dvm_debug_service.stopping, __ATOMIC_ACQUIRE));
    return ready > 0 && !waits[1].revents && (waits[0].revents & (POLLIN | POLLHUP)) &&
        !__atomic_load_n(&dvm_debug_service.stopping, __ATOMIC_ACQUIRE);
}


/* EN/RU: Remove only this service's original socket inode, never a replacement.
 * Удалить только original socket inode сервиса, не подменённый путь. */
static void remove_socket(void)
{
    struct stat current;
    if (dvm_debug_service.inode && !lstat(dvm_debug_service.path, &current) &&
        current.st_dev == dvm_debug_service.device && current.st_ino == dvm_debug_service.inode &&
        S_ISSOCK(current.st_mode))
    {
        unlink(dvm_debug_service.path);
    }
}


/* EN: Create a private0600 socket before VM threads. Refuse an existing pathname;
 * no stale-path deletion. Restore process umask before starting any extra thread.
 * RU: Создать private0600 socket до VM threads. Отказать существующему пути;
 * без удаления stale path. Вернуть umask до запуска дополнительного thread. */
int dvm_debug_start(const char *path)
{
    struct sockaddr_un address = {0};
    struct stat identity;
    mode_t previous;
    int bound;
    if (!path || !*path || strlen(path) >= sizeof(address.sun_path) || dvm_debug_enabled || !dvm_debug_session_init())
    {
        return 0;
    }
    dvm_debug_service.listener = -1;
    dvm_debug_service.input = -1;
    dvm_debug_service.output = -1;
    dvm_debug_service.lock = fvm_port_sync_create();
    if (!dvm_debug_service.lock)
    {
        return 0;
    }
    snprintf(dvm_debug_service.path, sizeof(dvm_debug_service.path), "%s", path);
    address.sun_family = AF_UNIX;
    snprintf(address.sun_path, sizeof(address.sun_path), "%s", path);
    dvm_debug_service.listener = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    previous = umask(0177);
    bound = dvm_debug_service.listener >= 0 &&
            !bind(dvm_debug_service.listener, (struct sockaddr *)&address, sizeof(address));
    umask(previous);
    if (bound && !lstat(path, &identity))
    {
        dvm_debug_service.device = identity.st_dev;
        dvm_debug_service.inode = identity.st_ino;
    }
    if (!bound || !dvm_debug_service.inode || listen(dvm_debug_service.listener, 8) ||
        !dvm_debug_transport_open_wake() || pthread_create(&dvm_debug_service.thread, NULL, dvm_debug_transport, NULL))
    {
        if (dvm_debug_service.listener >= 0)
        {
            close(dvm_debug_service.listener);
        }
        dvm_debug_transport_close_wake();
        remove_socket();
        fvm_port_sync_destroy(dvm_debug_service.lock);
        memset(&dvm_debug_service, 0, sizeof(dvm_debug_service));
        return 0;
    }
    dvm_debug_service.started = 1;
    dvm_debug_enabled = 1;
    return 1;
}


/* EN/RU: See debugger.h. / См. debugger.h. */
int dvm_debug_start_local(void)
{
    dvm_debug_service.listener = -1;
    dvm_debug_service.input = -1;
    dvm_debug_service.output = -1;
    return dvm_debug_session_init() && (dvm_debug_service.lock = fvm_port_sync_create()) != NULL;
}


/* EN: One bounded client command; slow/disconnected clients never retain VM roots.
 * Poll deadlines bound each read/write; transport storage is private native data.
 * RU: Одна bounded client command; slow/disconnected clients не удерживают VM roots.
 * Poll deadlines ограничивают read/write; storage — private native данные. */
static void client_command(int client)
{
    char input[DVM_DEBUG_COMMAND_BYTES];
    char output[4096];
    size_t used = 0;
    size_t sent = 0;
    int complete = 0;
    struct timespec deadline;
    if (!dvm_debug_io_begin(&deadline))
    {
        return;
    }
    while (used + 1 < sizeof(input) &&
           dvm_debug_io_wait(client, POLLIN, dvm_debug_service.stop_fd, &deadline))
    {
        ssize_t bytes = recv(client, input + used, sizeof(input) - used - 1, 0);
        if (bytes < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK))
        {
            continue;
        }
        if (bytes <= 0)
        {
            return;
        }
        used += (size_t)bytes;
        input[used] = 0;
        char *newline = strchr(input, '\n');
        if (newline)
        {
            *newline = 0;
            complete = 1;
            dvm_debug_command(input, output, sizeof(output));
            break;
        }
    }
    if (!complete)
    {
        return;
    }
    used = strlen(output);
    if (!dvm_debug_io_begin(&deadline))
    {
        return;
    }
    while (sent < used && dvm_debug_io_wait(client, POLLOUT, dvm_debug_service.stop_fd, &deadline))
    {
        ssize_t bytes = send(client, output + sent, used - sent, MSG_NOSIGNAL);
        if (bytes < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK))
        {
            continue;
        }
        if (bytes <= 0)
        {
            return;
        }
        sent += (size_t)bytes;
    }
}


/* EN/RU: Serve native control independently of every guest; detach inspector on exit.
 * Обслуживать native control независимо от guests; отключить inspector при выходе. */
void *dvm_debug_transport(void *argument)
{
    (void)argument;
    if (dvm_debug_service.input >= 0)
    {
        dvm_debug_pipe_loop();
        dvm_debug_inspector_stop();
        return NULL;
    }
    while (dvm_debug_transport_wait(dvm_debug_service.listener))
    {
        int client = accept4(dvm_debug_service.listener, NULL, NULL, SOCK_CLOEXEC | SOCK_NONBLOCK);
        if (client >= 0)
        {
            client_command(client);
            close(client);
        }
    }
    dvm_debug_inspector_stop();
    return NULL;
}


/* EN: Release every debug gate and join transport before GC shutdown. Disconnect
 * alone never calls this function and never resumes a retained continuation.
 * RU: Освободить debug gates и завершить transport до GC shutdown. Disconnect
 * сам по себе не вызывает эту функцию и не возобновляет retained continuation. */
void dvm_debug_quiesce(void)
{
    DebugTarget *target;
    if (!dvm_debug_service.lock)
    {
        return;
    }
    fvm_port_sync_lock(dvm_debug_service.lock);
    for (target = dvm_debug_service.targets; target; target = target->next)
    {
        fvm_port_sync_lock(target->wake);
        target->closing = 1;
        fvm_port_sync_signal_all(target->wake);
        fvm_port_sync_unlock(target->wake);
    }
    fvm_port_sync_unlock(dvm_debug_service.lock);
    dvm_debug_local_events_shutdown();
    __atomic_store_n(&dvm_debug_service.stopping, 1, __ATOMIC_RELEASE);
    dvm_debug_reload_notice();
    if (dvm_debug_service.started)
    {
        uint64_t wake = 1;
        ssize_t sent;
        do
        {
            sent = write(dvm_debug_service.stop_fd, &wake, sizeof(wake));
        } while (sent < 0 && errno == EINTR);
        pthread_join(dvm_debug_service.thread, NULL);
        dvm_debug_service.started = 0;
    }
    dvm_debug_mounted_dispose();
}


/* EN/RU: After all source/inspector joins, free cards and owned socket/mutex.
 * После source/inspector joins удалить cards и собственные socket/mutex. */
void dvm_debug_destroy(void)
{
    DebugTarget *target;
    if (!dvm_debug_service.lock)
    {
        return;
    }
    while ((target = dvm_debug_service.targets) != NULL)
    {
        dvm_debug_service.targets = target->next;
        fvm_port_sync_destroy(target->wake);
        free(target);
        __atomic_fetch_add(&dvm_debug_service.freed, 1, __ATOMIC_RELAXED);
    }
    if (dvm_debug_service.listener >= 0)
    {
        close(dvm_debug_service.listener);
    }
    if (dvm_debug_service.input >= 0)
    {
        close(dvm_debug_service.input);
        if (dvm_debug_service.output >= 0)
        {
            close(dvm_debug_service.output);
        }
    }
    if (dvm_debug_service.events)
    {
        close(dvm_debug_service.events);
    }
    dvm_debug_transport_close_wake();
    remove_socket();
    dvm_debug_catalog_clear();
    fvm_port_sync_destroy(dvm_debug_service.lock);
    dvm_debug_service.lock = NULL;
    if (!dvm_debug_enabled)
    {
        memset(&dvm_debug_service, 0, sizeof(dvm_debug_service));
        return;
    }
    fprintf(
        stderr,
        "NATIVEDEBUGGER made=%lu freed=%lu faults=%lu inspections=%lu inspector_joined=1 supervisor_joined=1 unhandled=%lu\n",
        __atomic_load_n(&dvm_debug_service.made, __ATOMIC_RELAXED),
        __atomic_load_n(&dvm_debug_service.freed, __ATOMIC_RELAXED),
        __atomic_load_n(&dvm_debug_service.faults, __ATOMIC_RELAXED),
        __atomic_load_n(&dvm_debug_service.inspections, __ATOMIC_RELAXED),
        __atomic_load_n(&dvm_debug_service.unhandled, __ATOMIC_RELAXED));
    memset(&dvm_debug_service, 0, sizeof(dvm_debug_service));
    dvm_debug_enabled = 0;
}
