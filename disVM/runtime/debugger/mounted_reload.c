/* Copyright (c) 2026 bhgv
 * EN: Replace a debugged application's root inside its existing runtime.
 * RU: Заменить корень отлаживаемого приложения в действующем рантайме.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "kernel.h"
#include "isa.h"
#include "internal.h"
#include "mounted_reload.h"
#include "../vfs/launch/runtime.h"
#include "../vfs/launch/context.h"
#include "../terminal_launch/live_modules.h"
#include "disvm/unibus_binding.h"
#include "script_symbols.h"
#include "runqueue.h"
#include "thread_port.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static DVM_LaunchHandoff startup; /* Retained live namespace and Unibus binding for the supervisor. */


/* EN/RU: See mounted_reload.h. / См. mounted_reload.h. */
int dvm_debug_mounted_prepare(const DVM_LaunchHandoff *launch)
{
    if (!dvm_namespace_retain(launch->group))
    {
        return 0;
    }
    startup.group = launch->group;
    if (launch->unibus && !dvm_launch_handoff_unibus(&startup, launch->unibus))
    {
        dvm_debug_mounted_dispose();
        return 0;
    }
    startup.description = launch->description;
    startup.local_role = launch->local_role;
    startup.reserved_fds = launch->reserved_fds;
    return 1;
}


/* EN/RU: See mounted_reload.h. / См. mounted_reload.h. */
void dvm_debug_mounted_dispose(void)
{
    dvm_namespace_release(startup.group);
    unibusrelease(startup.unibus);
    memset(&startup, 0, sizeof(startup));
}


/* EN: Read a bounded regular file from the host-authorized slot. Return its
 * owned bytes and size, or NULL on short read, extra data or unsafe file type.
 * RU: Прочитать ограниченный обычный файл из разрешённой позиции хоста.
 * Вернуть свои байты и размер либо NULL при неполном чтении или неверном типе. */
static unsigned char *stage_file(const char *path, size_t *size)
{
    struct stat status;
    *size = 0;
    int file = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    if (file < 0)
    {
        return NULL;
    }
    unsigned char *bytes = NULL;
    if (!fstat(file, &status) && S_ISREG(status.st_mode) && status.st_size > 4 &&
        status.st_size <= DVM_DEBUG_RELOAD_BYTES)
    {
        *size = (size_t)status.st_size;
        bytes = malloc(*size);
        size_t used = 0;
        while (bytes && used < *size)
        {
            ssize_t count = read(file, bytes + used, *size - used);
            if (count > 0)
            {
                used += (size_t)count;
            }
            else if (!count || errno != EINTR)
            {
                break;
            }
        }
        unsigned char extra;
        if (used != *size || read(file, &extra, 1) != 0)
        {
            free(bytes);
            bytes = NULL;
        }
    }
    close(file);
    return bytes;
}


/* EN: Native preparation ledger, retained across the supervisor's managed error guard.
 * RU: Журнал нативной подготовки, сохраняемый через managed error guard супервизора. */
typedef struct Replacement
{
    DVM_LaunchHandoff launch; /* Extra reference on the live mounted namespace for adoption. */
    const char *path; /* Borrowed absolute diagnostic image name. */
    unsigned char *image; /* Verified immutable Dis bytes. */
    size_t size; /* Exact Dis image length. */
    unsigned char *symbols; /* Optional .sbl bytes, moved into the catalog on success. */
    size_t symbols_size; /* Exact .sbl length, when read. */
    Module *module; /* Owned module until the caller releases it. */
    int pid; /* Published ID, assigned before the new owner executes. */
} Replacement;


/* [GC:] EN: Parse the staged image and admit its paused root on a dedicated owner.
 * RU: Разобрать подготовленный образ и принять остановленный корень на отдельном потоке. */
static int admit_replacement(void *argument)
{
    Replacement *request = argument;
    Dir metadata = {0};
    request->module = parsemod((char *)request->path, request->image, request->size, &metadata);
    if (!request->module)
    {
        return 0;
    }
    if (request->symbols)
    {
        SblMap *map = dvm_script_symbols_parse(request->symbols, request->symbols_size, NULL, 0);
        if (map && !strcmp(sblmap_module(map), request->module->name) &&
            sblmap_count(map) == (size_t)request->module->nprog)
        {
            request->module->script_symbols = map;
        }
        else
        {
            sblmap_destroy(map);
        }
    }
    DVM_LaunchCompletion completion = {.pid = &request->pid, .stop_at_entry = 1};
    DVM_LaunchHandoff *environment = request->launch.group ? &request->launch : NULL;
    return dvm_runtime_launch_child(request->module, environment, &completion) != NULL;
}


/* EN: Release debugger gates belonging to the former application before owner cancellation.
 * RU: Освободить шлюзы отладчика прежнего приложения перед отменой его задач. */
static void release_job(int previous)
{
    fvm_port_sync_lock(dvm_debug_service.lock);
    for (DebugTarget *target = dvm_debug_service.targets; target; target = target->next)
    {
        if (target->migration_job == previous)
        {
            fvm_port_sync_lock(target->wake);
            target->requested = 0;
            target->terminate = 1;
            fvm_port_sync_signal_all(target->wake);
            fvm_port_sync_unlock(target->wake);
        }
    }
    fvm_port_sync_unlock(dvm_debug_service.lock);
}


/* EN: Move the native presentation binding between acknowledged stops. The new
 * owner is parked before its first instruction and cannot concurrently use it.
 * Return -1 on invalidation, 0 while the new gate is pending, 1 on commit.
 * RU: Передать привязку отображения между подтверждёнными остановками. Новый
 * владелец ждёт перед первой инструкцией и ещё не использует привязку.
 * Вернуть -1 при отмене, 0 в ожидании новой остановки, 1 после фиксации. */
static int switch_binding(int previous, int replacement)
{
    DebugTarget *old = NULL;
    DebugTarget *next = NULL;
    fvm_port_sync_lock(dvm_debug_service.lock);
    for (DebugTarget *target = dvm_debug_service.targets; target; target = target->next)
    {
        if (target->pid == previous)
        {
            old = target;
        }
        else if (target->pid == replacement)
        {
            next = target;
        }
    }
    int result = old ? 0 : -1;
    if (old && next)
    {
        fvm_port_sync_lock(old->wake);
        fvm_port_sync_lock(next->wake);
        if (!old->process || !old->native_ready || old->closing || next->closing || next->terminate)
        {
            result = -1;
        }
        else if (next->process && next->native_ready && next->boundary)
        {
            DVM_RuntimeProcess *resident = (DVM_RuntimeProcess *)next->process;
            result = 1;
            if (!startup.group)
            {
                DVM_LaunchContext *context = ((DVM_RuntimeProcess *)old->process)->launch_context;
                if (context && !dvm_launch_context_retain(context))
                {
                    result = -1;
                }
                else
                {
                    dvm_launch_context_release(resident->launch_context);
                    resident->launch_context = context;
                }
            }
            else if (startup.unibus)
            {
                result = -1;
                if (!resident->unibus && unibusretain(startup.unibus))
                {
                    if (unibustransfer(startup.unibus, (uintptr_t)old->process, (uintptr_t)next->process))
                    {
                        resident->unibus = startup.unibus;
                        result = 1;
                    }
                    else
                    {
                        unibusrelease(startup.unibus);
                    }
                }
            }
        }
        fvm_port_sync_unlock(next->wake);
        fvm_port_sync_unlock(old->wake);
    }
    fvm_port_sync_unlock(dvm_debug_service.lock);
    return result;
}


/* EN: Return monotonic milliseconds, or -1 on a clock failure.
 * RU: Вернуть монотонное время в мс или -1 при отказе часов. */
static int64_t reload_millis(void)
{
    struct timespec now;
    return clock_gettime(CLOCK_MONOTONIC, &now) ? -1 :
        (int64_t)now.tv_sec * 1000 + now.tv_nsec / 1000000;
}


/* EN: Snapshot the cursor before inspecting target/registry locks.
 * RU: Снять курсор до чтения под замками целей и реестра. */
static unsigned long reload_cursor(void)
{
    FVM_PortSync *wake = dvm_debug_service.reload_wake;
    fvm_port_sync_lock(wake);
    unsigned long revision = dvm_debug_service.reload_revision;
    fvm_port_sync_unlock(wake);
    return revision;
}


/* EN: Sleep until a new revision, shutdown or the absolute deadline; no target lock held.
 * RU: Ждать новой ревизии, завершения или абсолютного срока; без замка цели. */
static int reload_changed(unsigned long revision, int64_t deadline)
{
    FVM_PortSync *wake = dvm_debug_service.reload_wake;
    int changed = 0;
    fvm_port_sync_lock(wake);
    while (!__atomic_load_n(&dvm_debug_service.stopping, __ATOMIC_ACQUIRE))
    {
        if (dvm_debug_service.reload_revision != revision)
        {
            changed = 1;
            break;
        }
        int64_t now = reload_millis();
        if (now < 0 || now >= deadline || !fvm_port_sync_wait_ms(wake, (unsigned long)(deadline - now)))
        {
            break;
        }
    }
    fvm_port_sync_unlock(wake);
    return changed;
}


/* EN: Wait for an acknowledged fresh entry with no managed reads in flight.
 * RU: Дождаться подтверждённой остановки на входе без обращения к управляемой памяти. */
static int replace_owner(int previous, int replacement)
{
    int64_t start = reload_millis();
    if (start < 0)
    {
        return 0;
    }
    int64_t deadline = start + 2000;
    do
    {
        unsigned long cursor = reload_cursor();
        int status = switch_binding(previous, replacement);
        if (status)
        {
            return status > 0;
        }
        if (!reload_changed(cursor, deadline))
        {
            break;
        }
    } while (reload_millis() < deadline);
    return 0;
}


/* EN: Cancel and release the entire requested job, including blocked descendants.
 * RU: Отменить и отпустить всю заданную группу, включая ожидающих потомков. */
static void retire_job(int pid)
{
    int64_t start = reload_millis();
    int64_t deadline = start + 2000;
    do
    {
        unsigned long cursor = reload_cursor();
        release_job(pid);
        if (!dvm_runtime_migration_job_live(pid, 1))
        {
            return;
        }
        if (start < 0 || !reload_changed(cursor, deadline))
        {
            break;
        }
    } while (reload_millis() < deadline);
}


/* EN/RU: See mounted_reload.h. / См. mounted_reload.h. */
int dvm_debug_replace_bytes(const char *path, uint32_t fingerprint, int previous, const char *previous_path,
    unsigned char *image, size_t size, unsigned char *symbols, size_t symbols_size)
{
    Replacement request = {.path = path, .image = image, .size = size, .symbols = symbols, .symbols_size = symbols_size};
    uint32_t hash = UINT32_C(2166136261);
    for (size_t at = 0; at < request.size; ++at)
    {
        hash = (hash ^ request.image[at]) * UINT32_C(16777619);
    }
    if (hash == fingerprint)
    {
        request.launch.local_role = startup.local_role;
        request.launch.description = startup.description;
        request.launch.reserved_fds = startup.reserved_fds;
        if (!startup.group || dvm_namespace_retain(startup.group))
        {
            request.launch.group = startup.group;
            if (dvm_debug_inspector_enter())
            {
                kprotect(admit_replacement, &request);
                dvm_debug_inspector_leave();
            }
        }
    }
    int committed = request.pid && replace_owner(previous, request.pid);
    if (committed)
    {
#ifdef DVM_TERMINAL_LAUNCH
        dvm_live_modules_primary(request.pid);
#endif
        retire_job(previous);
        dvm_debug_catalog_replace(previous_path, request.module,
            request.module->script_symbols ? &request.symbols : NULL, request.symbols_size);
        dvm_debug_reload_root(request.pid, request.module->path);
    }
    else if (request.pid)
    {
        retire_job(request.pid);
    }
    if (request.module && dvm_debug_inspector_enter())
    {
        unload(request.module);
        dvm_debug_inspector_leave();
    }
    dvm_namespace_release(request.launch.group);
    free(request.symbols);
    free(request.image);
    return committed ? request.pid : 0;
}


/* EN/RU: See mounted_reload.h. / См. mounted_reload.h. */
int dvm_debug_replace_root(const char *path, uint32_t fingerprint, int previous, const char *previous_path)
{
    size_t size, symbols_size;
    unsigned char *image = stage_file(path, &size);
    if (!image)
    {
        return 0;
    }
    char sidecar[PATH_MAX];
    size_t length = strlen(path);
    snprintf(sidecar, sizeof(sidecar), "%.*s.sbl", (int)(length - 4), path);
    unsigned char *symbols = stage_file(sidecar, &symbols_size);
    return dvm_debug_replace_bytes(path, fingerprint, previous, previous_path, image, size, symbols, symbols_size);
}
