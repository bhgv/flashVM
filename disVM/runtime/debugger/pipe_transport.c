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
#include "mounted_reload.h"
#include "thread_port.h"
#include <poll.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <errno.h>
#include <limits.h>


/* EN: Reload is opt-in and bound to the launcher-provided image and argv.
 * RU: Перезапуск разрешается явно для образа и аргументов, заданных при запуске. */
static char **reload_argv; /* Borrowed direct launch arguments until runtime shutdown. */
static int reload_argc, reload_fdarg, reload_eventarg, reload_pid, reload_start;
static int entry_pause; /* Initial stop requested on this launch before VM owners start. */
static int reload_slot = -1;
static char reload_image[PATH_MAX]; /* Absolute inactive file, from the host only. */
static char first_image[PATH_MAX]; /* First mounted reload slot, before alternating files. */
static int mounted_reload; /* Select in-process replacement for an ordinary mounted application. */
static char reload_root_path[DVM_DIAG_PATH_BYTES]; /* Last root catalog key, published with its PID. */
static uint32_t reload_fingerprint; /* Exact approved bytes for the next mounted replacement. */

int dvm_debug_reload_configure(int argc, char **argv, int fdarg, int eventarg, const struct DVM_LaunchHandoff *mounted)
{
    const char *image = getenv("DVM_DEBUG_RELOAD_IMAGE");
    size_t size = image ? strlen(image) : 0;
    if (fdarg > 0 && size > 4 && size + sizeof(".next") < sizeof(reload_image) &&
        image[0] == '/' && !strcmp(image + size - 4, ".dis"))
    {
        if (mounted && !dvm_debug_mounted_prepare(mounted))
        {
            return 0;
        }
        mounted_reload = mounted != NULL;
        memcpy(first_image, image, size + 1);
        reload_slot = !strcmp(argv[argc - 1], image);
        if (reload_slot)
        {
            snprintf(reload_image, sizeof(reload_image), "%.*s.next.dis", (int)(size - 4), image);
        }
        else
        {
            memcpy(reload_image, image, size + 1);
        }
        reload_argv = argv;
        reload_argc = argc;
        reload_fdarg = fdarg;
        reload_eventarg = eventarg;
        reload_start = getenv("DVM_DEBUG_RELOADED") != NULL;
        unsetenv("DVM_DEBUG_RELOADED");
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
    return (reload_start || entry_pause) && pid == __atomic_load_n(&reload_pid, __ATOMIC_ACQUIRE);
}


/* EN/RU: See debugger.h. / См. debugger.h. */
void dvm_debug_pause_entry(void)
{
    entry_pause = 1;
}

/* EN: Check the fixed inactive file is the current compiler product before replacing the process.
 * RU: Сверить неактивный файл с результатом этой компиляции до замены процесса. */
static int image_matches(uint32_t fingerprint)
{
    struct stat status;
    unsigned char bytes[4096];
    uint32_t hash = UINT32_C(2166136261);
    int input = open(reload_image, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (input < 0)
    {
        return 0;
    }
    int valid = !fstat(input, &status) && S_ISREG(status.st_mode) && status.st_size > 4 &&
        status.st_size <= 2 * 1024 * 1024;
    off_t read_bytes = 0;
    while (valid && read_bytes < status.st_size)
    {
        ssize_t size = read(input, bytes, sizeof(bytes));
        if (size <= 0 || size > status.st_size - read_bytes)
        {
            valid = 0;
            break;
        }
        for (ssize_t i = 0; i < size; ++i)
        {
            hash = (hash ^ bytes[i]) * UINT32_C(16777619);
        }
        read_bytes += size;
    }
    close(input);
    return valid && hash == fingerprint;
}

int dvm_debug_reload_admit(const DebugTarget *target, unsigned long steps, uint32_t fingerprint)
{
    int valid = dvm_debug_reload_slot() >= 0 && target->pid == __atomic_load_n(&reload_pid, __ATOMIC_ACQUIRE) &&
        target->native_ready && target->requested && !target->closing && !target->terminate &&
        !target->migration_requested && !target->migration_sealed && target->steps == steps &&
        (mounted_reload || image_matches(fingerprint));
    if (valid && mounted_reload)
    {
        reload_fingerprint = fingerprint;
    }
    return valid;
}


/* EN: Alternate the fixed host slots after the new mounted root is admitted.
 * RU: Переключить закреплённые пути хоста после приёма нового корня с маунтом. */
static int replace_mounted(void)
{
    int previous = __atomic_load_n(&reload_pid, __ATOMIC_ACQUIRE);
    int pid = dvm_debug_mounted_replace(reload_image, reload_fingerprint, previous, reload_root_path);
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


/* EN: Exec this host with the same launch capabilities and a new root image.
 * RU: Перезапустить этот хост с теми же разрешениями и новым корневым образом. */
static void reload_exec(void)
{
    int input = fcntl(dvm_debug_service.input, F_DUPFD, 3);
    int output = fcntl(dvm_debug_service.output, F_DUPFD, 3);
    int events = reload_eventarg > 0 ? fcntl(dvm_debug_service.events, F_DUPFD, 3) : -1;
    if (input >= 0 && output >= 0 && (reload_eventarg < 0 || events >= 0) &&
        setenv("DVM_DEBUG_RELOADED", "1", 1) == 0)
    {
        char in_string[24], out_string[24], event_string[24];
        char *previous = reload_argv[reload_argc - 1];
        char *previous_input = reload_argv[reload_fdarg];
        char *previous_output = reload_argv[reload_fdarg + 1];
        char *previous_events = events >= 0 ? reload_argv[reload_eventarg] : NULL;
        snprintf(in_string, sizeof(in_string), "%d", input);
        snprintf(out_string, sizeof(out_string), "%d", output);
        reload_argv[reload_argc - 1] = reload_image;
        reload_argv[reload_fdarg] = in_string;
        reload_argv[reload_fdarg + 1] = out_string;
        if (events >= 0)
        {
            snprintf(event_string, sizeof(event_string), "%d", events);
            reload_argv[reload_eventarg] = event_string;
        }
        execv("/proc/self/exe", reload_argv);
        reload_argv[reload_argc - 1] = previous;
        reload_argv[reload_fdarg] = previous_input;
        reload_argv[reload_fdarg + 1] = previous_output;
        if (events >= 0)
        {
            reload_argv[reload_eventarg] = previous_events;
        }
        unsetenv("DVM_DEBUG_RELOADED");
    }
    if (input >= 0)
    {
        close(input);
    }
    if (output >= 0)
    {
        close(output);
    }
    if (events >= 0)
    {
        close(events);
    }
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
        pthread_create(&dvm_debug_service.thread, NULL, dvm_debug_transport, NULL))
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
    if (dvm_debug_service.events)
    {
        ssize_t sent;
        do
        {
            sent = send(dvm_debug_service.events, "!", 1, MSG_DONTWAIT | MSG_NOSIGNAL);
        } while (sent < 0 && errno == EINTR);
    }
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
    unsigned int attempt;
    for (attempt = 0; attempt < 4 && sent < count; attempt++)
    {
        struct pollfd wait = {dvm_debug_service.output, POLLOUT, 0};
        ssize_t bytes;
        if (poll(&wait, 1, 25) <= 0)
        {
            continue;
        }
        bytes = write(dvm_debug_service.output, output + sent, count - sent);
        if (bytes > 0)
        {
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
    if (reload_start)
    {
        reply("{\"ok\":true,\"reloaded\":true}\n");
    }
    while (!__atomic_load_n(&dvm_debug_service.stopping, __ATOMIC_ACQUIRE))
    {
        char chunk[256];
        struct pollfd wait = {dvm_debug_service.input, POLLIN, 0};
        ssize_t count;
        ssize_t index;
        if (poll(&wait, 1, 25) <= 0)
        {
            continue;
        }
        count = read(dvm_debug_service.input, chunk, sizeof(chunk));
        if (count <= 0)
        {
            fvm_port_thread_sleep_us(25000);
            continue;
        }
        for (index = 0; index < count; index++)
        {
            if (chunk[index] == '\n')
            {
                command[used] = 0;
                if (!discard)
                {
                    dvm_debug_command(command, output, sizeof(output));
                    if (!output[0] && mounted_reload)
                    {
                        int pid = replace_mounted();
                        if (pid)
                        {
                            snprintf(output, sizeof(output), "{\"ok\":true,\"reloaded\":true,\"pid\":%d}\n", pid);
                        }
                        else
                        {
                            snprintf(output, sizeof(output), "{\"ok\":false,\"error\":\"mounted replacement refused\"}\n");
                        }
                        reply(output);
                    }
                    else if (!output[0])
                    {
                        reload_exec();
                        reply("{\"ok\":false,\"error\":\"could not re-execute DisVM\"}\n");
                    }
                    else
                    {
                        reply(output);
                    }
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
}
