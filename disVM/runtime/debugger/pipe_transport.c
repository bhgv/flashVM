/* Copyright (c) 2026 bhgv
 * EN: Explicit inherited debugger pipes, independent from application stdio.
 * RU: Explicit inherited debugger pipes, независимо от application stdio.
 */
#define _GNU_SOURCE
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "internal.h"
#include "io_deadline.h"
#include "mounted_reload.h"
#include "thread_port.h"
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/socket.h>
#include <errno.h>
#include <limits.h>


static int reload_pid; /* Published ID of the only root eligible for replacement. */
static int entry_pause; /* Initial stop requested on this launch before VM owners start. */
static int reload_slot = -1; /* Active index of the launcher-authorized output slot. */
static char reload_image[PATH_MAX]; /* Absolute inactive file, from the host only. */
static char first_image[PATH_MAX]; /* First reload slot, before alternating files. */
static char reload_root_path[DVM_DIAG_PATH_BYTES]; /* Last root catalog key, published with its PID. */
static uint32_t reload_fingerprint; /* Exact approved bytes for the pending replacement. */

#include "reload_upload.inc"

/* EN: Authorize alternating host image slots and optionally retain a mounted launch.
 * RU: Разрешить чередование двух путей образа и при необходимости удержать окружение маунта. */
int dvm_debug_reload_configure(const char *entry, const struct DVM_LaunchHandoff *mounted)
{
    const char *image = getenv("DVM_DEBUG_RELOAD_IMAGE");
    size_t size = image ? strlen(image) : 0;
    if (size <= 4 || size + sizeof(".next") >= sizeof(reload_image) ||
        image[0] != '/' || strcmp(image + size - 4, ".dis"))
    {
        return 1;
    }
    if (mounted && !dvm_debug_mounted_prepare(mounted))
    {
        return 0;
    }
    memcpy(first_image, image, size + 1);
    reload_slot = !strcmp(entry, image);
    if (reload_slot)
    {
        snprintf(reload_image, sizeof(reload_image), "%.*s.next.dis", (int)(size - 4), image);
    }
    else
    {
        memcpy(reload_image, image, size + 1);
    }
    return 1;
}

/* EN: Publish the current root ID and bounded path before admitting commands for it.
 * RU: Опубликовать PID корня и ограниченный путь перед приёмом его команд. */
void dvm_debug_reload_root(int pid, const char *path)
{
    if (path && strlen(path) < sizeof(reload_root_path))
    {
        strcpy(reload_root_path, path);
    }
    else
    {
        reload_root_path[0] = 0;
    }
    __atomic_store_n(&reload_pid, pid, __ATOMIC_RELEASE);
}

int dvm_debug_reload_slot(void)
{
    return dvm_debug_service.listener < 0 ? reload_slot : -1;
}

int dvm_debug_reload_initial_stop(int pid)
{
    return entry_pause && pid == __atomic_load_n(&reload_pid, __ATOMIC_ACQUIRE);
}


/* EN/RU: See debugger.h. / См. debugger.h. */
void dvm_debug_pause_entry(void)
{
    entry_pause = 1;
}

/* EN: Admit only an exact retained root stop. The supervisor reads and checks the image after unlocking.
 * RU: Принять запрос только на точной остановке корня. Супервизор сверит образ после снятия блокировки. */
int dvm_debug_reload_admit(const DebugTarget *target, unsigned long steps, uint32_t fingerprint, int memory)
{
    int valid = dvm_debug_reload_slot() >= 0 && target->pid == __atomic_load_n(&reload_pid, __ATOMIC_ACQUIRE) &&
        target->native_ready && target->requested && !target->closing && !target->terminate &&
        !target->migration_requested && !target->migration_sealed && target->steps == steps &&
        (!memory || (upload.image && upload.symbols && upload.received[0] == upload.sizes[0] &&
            upload.received[1] == upload.sizes[1]));
    if (valid)
    {
        reload_fingerprint = fingerprint;
        reload_memory = memory;
    }
    return valid;
}


/* EN: Alternate the fixed host slots after the new root is admitted.
 * RU: Переключить закреплённые пути хоста после приёма нового корня. */
static int replace_root(void)
{
    int previous = __atomic_load_n(&reload_pid, __ATOMIC_ACQUIRE);
    int pid;
    if (reload_memory)
    {
        pid = dvm_debug_replace_bytes(reload_image, reload_fingerprint, previous, reload_root_path,
            upload.image, upload.sizes[0], upload.symbols, upload.sizes[1]);
        memset(&upload, 0, sizeof(upload));
    }
    else
    {
        pid = dvm_debug_replace_root(reload_image, reload_fingerprint, previous, reload_root_path);
    }
    if (pid)
    {
        reload_slot ^= 1;
        size_t length = strlen(first_image);
        if (reload_slot)
        {
            snprintf(reload_image, sizeof(reload_image), "%.*s.next.dis", (int)(length - 4), first_image);
        }
        else
        {
            memcpy(reload_image, first_image, length + 1);
        }
    }
    return pid;
}


/* EN/RU: Duplicate caller's private endpoints and start supervisor before VM owners.
 * Дублировать private endpoints caller и запустить supervisor до VM owners. */
int dvm_debug_start_fds(int input, int output, int events)
{
    int mode;
    if (input < 3 || output < 3 || input == output || dvm_debug_enabled || !dvm_debug_session_init())
    {
        return 0;
    }
    mode = fcntl(input, F_GETFL);
    if (mode < 0 || (mode & O_ACCMODE) == O_WRONLY)
    {
        return 0;
    }
    mode = fcntl(output, F_GETFL);
    if (mode < 0 || (mode & O_ACCMODE) == O_RDONLY)
    {
        return 0;
    }
    if (events >= 0)
    {
        struct sockaddr_storage peer;
        socklen_t size = sizeof(peer);
        socklen_t mode_size = sizeof(mode);
        if (events < 3 || events == input || events == output ||
            getsockopt(events, SOL_SOCKET, SO_TYPE, &mode, &mode_size) || mode != SOCK_STREAM ||
            getpeername(events, (struct sockaddr *)&peer, &size))
        {
            return 0;
        }
        dvm_debug_service.events = fcntl(events, F_DUPFD_CLOEXEC, 3);
        if (dvm_debug_service.events < 0)
        {
            dvm_debug_service.events = 0;
            return 0;
        }
    }
    dvm_debug_service.listener = -1;
    dvm_debug_service.input = fcntl(input, F_DUPFD_CLOEXEC, 3);
    dvm_debug_service.output = fcntl(output, F_DUPFD_CLOEXEC, 3);
    dvm_debug_service.lock = fvm_port_sync_create();
    if (dvm_debug_service.input < 0 || dvm_debug_service.output < 0 || !dvm_debug_service.lock ||
        fcntl(dvm_debug_service.input, F_SETFL, O_NONBLOCK) < 0 ||
        fcntl(dvm_debug_service.output, F_SETFL, O_NONBLOCK) < 0 ||
        !dvm_debug_transport_open_wake() || pthread_create(&dvm_debug_service.thread, NULL, dvm_debug_transport, NULL))
    {
        if (dvm_debug_service.input >= 0)
        {
            close(dvm_debug_service.input);
        }
        if (dvm_debug_service.output >= 0)
        {
            close(dvm_debug_service.output);
        }
        if (dvm_debug_service.lock)
        {
            fvm_port_sync_destroy(dvm_debug_service.lock);
        }
        if (dvm_debug_service.events)
        {
            close(dvm_debug_service.events);
        }
        dvm_debug_transport_close_wake();
        memset(&dvm_debug_service, 0, sizeof(dvm_debug_service));
        return 0;
    }
    dvm_debug_service.started = 1;
    dvm_debug_enabled = 1;
    return 1;
}


/* EN: Each byte asks for a fresh snapshot. A full stream already carries that request.
 * RU: Один байт запрашивает свежий снимок. В полном сокете такой запрос уже есть. */
void dvm_debug_notice(void)
{
    dvm_debug_reload_notice();
    if (dvm_debug_service.events)
    {
        ssize_t sent;
        do
        {
            sent = send(dvm_debug_service.events, "!", 1, MSG_DONTWAIT | MSG_NOSIGNAL);
        } while (sent < 0 && errno == EINTR);
    }
}


/* EN/RU: See internal.h. / См. internal.h. */
void dvm_debug_notice_key(const char *key)
{
    dvm_debug_notice();
    dvm_debug_local_events_notice(key);
}


/* EN/RU: Send one bounded native reply, dropping a slow client's output after100ms.
 * Отправить bounded native reply, отбросить output медленного клиента через100ms. */
static void reply(const char *output)
{
    size_t count = strlen(output);
    if (dvm_debug_service.output < 0)
    {
        return;
    }
    size_t sent = 0;
    struct timespec deadline;
    if (dvm_debug_io_begin(&deadline))
    {
        while (sent < count &&
               dvm_debug_io_wait(dvm_debug_service.output, POLLOUT, dvm_debug_service.stop_fd, &deadline))
        {
            ssize_t bytes = write(dvm_debug_service.output, output + sent, count - sent);
            if (bytes < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK))
            {
                continue;
            }
            if (bytes <= 0)
            {
                break;
            }
            sent += (size_t)bytes;
        }
    }
    if (sent != count)
    {
        /* A truncated stream cannot be reused as if it had complete replies. */
        close(dvm_debug_service.output);
        dvm_debug_service.output = -1;
    }
}


/* EN: Frame native commands within the shared input bound and a 4096-byte reply. EOF preserves
 * retained targets and waits without spinning; runtime shutdown releases gates.
 * RU: Разделять команды по общей границе ввода и ответам до 4096 байт. EOF сохраняет
 * retained targets и ждёт без spinning; runtime shutdown освобождает gates. */
void dvm_debug_pipe_loop(void)
{
    char command[DVM_DEBUG_COMMAND_BYTES];
    char output[4096];
    size_t used = 0;
    int discard = 0;
    while (dvm_debug_transport_wait(dvm_debug_service.input))
    {
        char chunk[256];
        ssize_t count = read(dvm_debug_service.input, chunk, sizeof(chunk));
        ssize_t index;
        if (count < 0 && (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK))
        {
            continue;
        }
        if (count <= 0)
        {
            /* EOF cannot become readable again on a private command stream.
             * Retain stopped owners until the independent shutdown signal. */
            dvm_debug_transport_wait(-1);
            break;
        }
        for (index = 0; index < count; index++)
        {
            if (chunk[index] == '\n')
            {
                command[used] = 0;
                if (!discard)
                {
                    if (!reload_upload(command, output, sizeof(output)))
                    {
                        dvm_debug_command(command, output, sizeof(output));
                    }
                    if (!output[0])
                    {
                        int pid = replace_root();
                        if (pid)
                        {
                            snprintf(output, sizeof(output), "{\"ok\":true,\"reloaded\":true,\"pid\":%d}\n", pid);
                        }
                        else
                        {
                            snprintf(output, sizeof(output), "{\"ok\":false,\"error\":\"application replacement refused\"}\n");
                        }
                    }
                    reply(output);
                }
                used = 0;
                discard = 0;
            }
            else if (used + 1 < sizeof(command) && !discard)
            {
                command[used++] = chunk[index];
            }
            else
            {
                discard = 1;
            }
        }
    }
    clear_upload();
}
