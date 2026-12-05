/* Copyright (c) 2026 bhgv
 * EN: Publish the frozen source's exact Styx program context through an existing caller binding.
 * RU: Опубликовать точный контекст остановленного источника через существующую привязку Styx.
 */
#include "lib9.h"
#include "dat.h"
#include "fns.h"
#include "interp.h"
#include "isa.h"
#include "runt.h"
#include "runqueue.h"
#include "managed_workers.h"
#include "launch_files.h"
#include "debugger/internal.h"
#include "debugger/migration_source.h"
#include "vfs/program_view.h"
#include "vfs/launch/route.h"
#include "client.h"
#include "dis_upload.h"
#include "terminal_launch/paired_relay.h"
#include "state.h"
#include "activation.h"
#include "disconnect.h"
#include "permit.h"
#include "mounted.h"
#include <ctype.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

extern int dvm_runtime_request_guest_cancel(int pid); /* Existing private native termination route. */


/* EN/RU: Native source pins held from export through destination completion.
 * Нативные ссылки источника удерживаются от выдачи до завершения получателя. */
typedef struct MountedMove
{
    StyxClient *client; /* Borrowed from registered mount until join. */
    DVM_Namespace *group; /* Source namespace, retained under the pause gate. */
    DVM_LaunchFiles *files; /* Source descriptor and variable grants, retained. */
    DVM_Provider *capabilities; /* Existing capability roots retained for the reverse Styx tree. */
    DvmPairedRelay *relay; /* Borrowed from capabilities until the restored job exits. */
    uint32_t private_files; /* Capability-opened FDs used by the frozen snapshot. */
    unsigned char *snapshot; /* Owned immutable copy for the upload worker. */
    size_t size; /* Exact snapshot bytes. */
    size_t position; /* Current prefix accepted by the streaming uploader. */
    MigrationMember *members; /* Native-only identities to observe after fencing. */
    struct DVM_MigrationGroup *previous; /* Earlier destination admission held through this hop. */
    size_t member_count; /* Number of source owners in the immutable snapshot. */
    int pid; /* Source debugger PID, scoped to this session. */
    int withdrawn; /* The destination has taken over and the original owners are retiring. */
    DVM_MigrationDisconnect disconnect; /* Prepared recipient policy for this move. */
    unsigned long sequence; /* Frozen instruction sequence for retirement. */
    char name[DVM_NS_PATH_LIMIT]; /* Validated named upload slot. */
    char path[DVM_NS_PATH_LIMIT]; /* Runtime-visible qualified launch path. */
} MountedMove;


/* EN/RU: Native transfer phases observed by private debugger clients. / Этапы видны приватному отладчику. */
enum
{
    MoveIdle, /* No request has started. */
    MoveUpload, /* Streaming the immutable data through the existing Styx receiver. */
    MovePrepare, /* Waiting for the destination to prepare the continuation. */
    MoveCommit, /* Receiver decides whether the continuation runs. */
    MoveRetire, /* Destination activation was confirmed and source retirement was requested. */
    MoveWait, /* Waiting for the admitted job's result. */
    MoveDone, /* Destination reported successful completion. */
    MoveRefused, /* Provided mount is unavailable. */
    MoveUploadRefused, /* Snapshot was not confirmed. */
    MoveRouteRefused, /* Named program lacks a qualified launch route. */
    MoveViewRefused, /* Existing launch grant could not be captured. */
    MoveGrantRefused, /* The source context could not be published. */
    MovePrepareRefused, /* The receiver refused preparation. */
    MoveFenceRefused, /* The original group stopped matching the snapshot. */
    MoveDestinationFailed, /* Destination reported failure after source retirement. */
    MoveUncertain, /* Source retired, destination exit outcome may require inspection. */
    MoveHeld /* Publication uncertain; original owners remain sealed and in memory. */
};

static pthread_mutex_t session_lock = PTHREAD_MUTEX_INITIALIZER; /* Protect session registration and worker join. */
static pthread_t worker; /* Only one transfer per configured native mount at a time. */
static int joinable; /* Worker thread retained until joined. */
static int phase; /* Atomic migration phase for debugger and controller. */
static uint64_t report_until; /* Bounded native lifetime for reading the final outcome. */
static StyxClient *session_client; /* Borrowed registered mount client. */
static const char *session_path; /* Borrowed mount path, valid until the caller joins. */


/* EN: Return a debugger card under the live registry lock.
 * RU: Найти карточку отладчика под замком действующего реестра. */
static DebugTarget *find_target(int pid)
{
    DebugTarget *target = dvm_debug_service.targets;
    while (target && target->pid != pid)
    {
        target = target->next;
    }
    return target;
}


/* EN: Test the exact saved snapshot while both debugger locks prevent reentry.
 * RU: Проверить точный снимок под обоими замками, исключающими повторный вход. */
static int frozen(const DebugTarget *target, unsigned long sequence)
{
    return target->steps == sequence && target->migration_state && target->process &&
        target->native_ready && target->requested && !target->terminate && !target->fault &&
        target->boundary && __atomic_load_n(&target->interpreter_only, __ATOMIC_ACQUIRE);
}


/* EN: Own native copies and grants before releasing the source's pause card.
 * RU: Удержать нативные копии и выдачи до освобождения карточки источника. */
static int pin_move(MountedMove *move)
{
    int ready = 0;
    fvm_port_sync_lock(dvm_debug_service.lock);
    DebugTarget *target = find_target(move->pid);
    if (target)
    {
        fvm_port_sync_lock(target->wake);
        if (frozen(target, move->sequence))
        {
            const DVM_RuntimeProcess *process = (const DVM_RuntimeProcess *)target->process;
            move->snapshot = malloc(target->migration_length);
            move->member_count = target->migration_member_count;
            move->members = calloc(move->member_count, sizeof(*move->members));
            if (move->snapshot && move->members && move->member_count && dvm_namespace_retain(process->namespace_group))
            {
                move->group = process->namespace_group;
                if (dvm_launch_files_retain(process->launch_files))
                {
                    move->files = process->launch_files;
                    if (dvm_provider_retain(target->migration_grants.root))
                    {
                        move->capabilities = target->migration_grants.root;
                        move->relay = target->migration_grants.ui_relay;
                        move->private_files = target->migration_grants.private_files;
                        move->size = target->migration_length;
                        memcpy(move->snapshot, target->migration_state, move->size);
                        memcpy(move->members, target->migration_members, move->member_count * sizeof(*move->members));
                        if (dvm_migration_completion_retain(process->migration_group))
                        {
                            move->previous = process->migration_group;
                            ready = 1;
                        }
                    }
                }
            }
        }
        fvm_port_sync_unlock(target->wake);
    }
    fvm_port_sync_unlock(dvm_debug_service.lock);
    return ready;
}


/* EN: Observe owner withdrawal, leaving the address, files and variable tree pinned.
 * RU: Дождаться ухода владельца, удерживая адрес, файлы и дерево переменных. */
static int wait_retired(const MountedMove *move)
{
    const struct timespec interval = {0, 10000000};
    for (unsigned i = 0; i < 3000; i++)
    {
        fvm_port_sync_lock(dvm_debug_service.lock);
        int retired = 1;
        for (size_t j = 0; j < move->member_count; j++)
        {
            if (find_target(move->members[j].pid))
            {
                retired = 0;
                break;
            }
        }
        fvm_port_sync_unlock(dvm_debug_service.lock);
        if (retired)
        {
            return 1;
        }
        if (!styxclientalive(move->client))
        {
            break;
        }
        nanosleep(&interval, NULL);
    }
    return 0;
}


/* EN: Supply the next bounded span to the ordinary C upload API.
 * RU: Передать следующую ограниченную область штатному API загрузки на C. */
static size_t read_snapshot(void *state, void *bytes, size_t capacity)
{
    MountedMove *move = state;
    size_t count = move->size - move->position;
    if (count > capacity)
    {
        count = capacity;
    }
    memcpy(bytes, move->snapshot + move->position, count);
    move->position += count;
    return count;
}


/* EN: Release private worker pins after the last remote use.
 * RU: Освободить ссылки рабочего потока после последнего удалённого использования. */
static void free_move(MountedMove *move, int failed)
{
    dvm_migration_completion_release(move->previous, move->withdrawn && failed);
    dvm_namespace_release(move->group);
    dvm_launch_files_release(move->files);
    dvm_provider_release(move->capabilities);
    free(move->snapshot);
    free(move->members);
    free(move);
}


/* EN: Activate an admitted remote task while its exact source remains paused.
 * RU: Запустить подготовленную удалённую задачу, удерживая точный источник на паузе. */
static int activate_move(MountedMove *move, DVM_LaunchAddress *address, DVM_MigrationPermit *permit)
{
    if ((move->relay && !dvm_paired_relay_admit(move->relay, 0)) ||
        !dvm_debug_migration_change(move->pid, move->sequence, DVM_MIGRATION_SEAL))
    {
        return MoveFenceRefused;
    }
    dvm_migration_permit_offer(permit);
    __atomic_store_n(&phase, MoveCommit, __ATOMIC_RELEASE);
    uint32_t pid = (uint32_t)move->pid;
    DVM_LaunchDelivery started = dvm_launch_address_send_process(address, pid,
        DVM_MIGRATION_START, sizeof(DVM_MIGRATION_START) - 1);
    if (started == DVM_LAUNCH_UNKNOWN && styxclientalive(move->client))
    {
        /* EN: Replay only the idempotent admission, on this exact session.
         * RU: Повторить только идемпотентный допуск в этой же сессии. */
        DVM_LaunchDelivery confirmation = dvm_launch_address_send_process(address, pid,
            DVM_MIGRATION_START, sizeof(DVM_MIGRATION_START) - 1);
        if (confirmation == DVM_LAUNCH_DELIVERED || confirmation == DVM_LAUNCH_FAILED)
        {
            started = confirmation;
        }
    }
    if (started != DVM_LAUNCH_DELIVERED)
    {
        int refused = started != DVM_LAUNCH_UNKNOWN || dvm_migration_permit_revoke(permit);
        return refused &&
            dvm_debug_migration_change(move->pid, move->sequence, DVM_MIGRATION_RELEASE) ?
            MovePrepareRefused : MoveHeld;
    }
    if ((move->relay && !dvm_paired_relay_admit(move->relay, 1)) ||
        !dvm_debug_migration_change(move->pid, move->sequence, DVM_MIGRATION_WITHDRAW))
    {
        return MoveHeld;
    }
    move->withdrawn = 1;
    __atomic_store_n(&phase, MoveRetire, __ATOMIC_RELEASE);
    if (!wait_retired(move))
    {
        return MoveUncertain;
    }
    __atomic_store_n(&phase, MoveWait, __ATOMIC_RELEASE);
    DVM_LaunchDelivery result = dvm_launch_address_send_process(address, pid,
        DVM_MIGRATION_WAIT, sizeof(DVM_MIGRATION_WAIT) - 1);
    return result == DVM_LAUNCH_DELIVERED ? MoveDone :
        result == DVM_LAUNCH_FAILED ? MoveDestinationFailed : MoveUncertain;
}


/* EN: Reuse the normal process-scoped caller publication and the launch reply fid.
 * RU: Использовать штатную выдачу контекста процесса и fid результата запуска. */
static int send_move(MountedMove *move)
{
    if (styxdisupload(move->client, move->name, move->size, read_snapshot, move) != 1)
    {
        return MoveUploadRefused;
    }
    DVM_Provider *target = NULL;
    DVM_LaunchAddress *address = dvm_launch_route_resolve_source(move->group, move->path,
        DVM_ORIGIN_TERMINAL, &target);
    int outcome = MoveRouteRefused;
    DVM_CallerBinding binding;
    if (address && dvm_launch_address_uses_process(address) && dvm_provider_caller_binding(target, &binding))
    {
        DVM_MigrationPermit *permit;
        DVM_Provider *capabilities = dvm_migration_permit_view(move->capabilities, &permit);
        DVM_Provider *tree = capabilities ? dvm_program_current_migration(move->group, move->files,
            (uint32_t)move->pid, capabilities, move->private_files) : NULL;
        void *lease = tree ? binding.begin(binding.state, target, tree, (uint32_t)move->pid) : NULL;
        outcome = tree ? MoveGrantRefused : MoveViewRefused;
        if (lease)
        {
            char payload[DVM_MIGRATION_SOURCE_CAPACITY];
            size_t length = dvm_migration_source_payload(payload, &move->disconnect);
            __atomic_store_n(&phase, MovePrepare, __ATOMIC_RELEASE);
            DVM_LaunchDelivery prepared = dvm_launch_address_send_process(address, (uint32_t)move->pid,
                payload, length);
            outcome = prepared == DVM_LAUNCH_DELIVERED ? activate_move(move, address, permit) : MovePrepareRefused;
            if (move->relay)
            {
                dvm_paired_relay_stop(move->relay);
            }
            binding.end(binding.state, lease);
        }
        dvm_provider_release(tree);
        dvm_provider_release(capabilities);
    }
    dvm_launch_address_free(address);
    dvm_provider_release(target);
    return outcome;
}


/* EN: Read seconds on the same monotonic clock as the bounded result lifetime.
 * RU: Прочитать секунды монотонных часов, определяющих время выдачи результата. */
static uint64_t clock_seconds(void)
{
    struct timespec time;
    return clock_gettime(CLOCK_MONOTONIC, &time) ? 0 : (uint64_t)time.tv_sec;
}


/* EN: A native-only transfer owns no resident or live register accessor.
 * RU: Нативный перенос не владеет резидентом или доступом к живым регистрам. */
static void *move_worker(void *argument)
{
    MountedMove *move = argument;
    int result = send_move(move);
    if (move->relay)
    {
        dvm_paired_relay_stop(move->relay);
    }
    free_move(move, result != MoveDone);
    if (result == MoveDone || result == MoveDestinationFailed || result == MoveUncertain)
    {
        uint64_t now = clock_seconds();
        if (now)
        {
            __atomic_store_n(&report_until, now + 2, __ATOMIC_RELEASE);
        }
    }
    __atomic_store_n(&phase, result, __ATOMIC_RELEASE);
    return NULL;
}


/* EN/RU: See mounted.h. / См. mounted.h. */
void dvm_migration_mount_begin(StyxClient *client, const char *path)
{
    pthread_mutex_lock(&session_lock);
    __atomic_store_n(&session_client, client, __ATOMIC_RELEASE);
    session_path = path;
    __atomic_store_n(&report_until, 0, __ATOMIC_RELEASE);
    __atomic_store_n(&phase, MoveIdle, __ATOMIC_RELEASE);
    pthread_mutex_unlock(&session_lock);
}


/* EN/RU: See mounted.h. / См. mounted.h. */
void dvm_migration_mount_end(void)
{
    pthread_mutex_lock(&session_lock);
    if (joinable)
    {
        pthread_join(worker, NULL);
        joinable = 0;
    }
    __atomic_store_n(&session_client, NULL, __ATOMIC_RELEASE);
    session_path = NULL;
    pthread_mutex_unlock(&session_lock);
}


/* EN/RU: See mounted.h. / См. mounted.h. */
int dvm_migration_mount_distinct(const StyxClient *client)
{
    StyxClient *selected = __atomic_load_n(&session_client, __ATOMIC_ACQUIRE);
    return selected && selected != client;
}


/* EN/RU: See mounted.h. / См. mounted.h. */
int dvm_migration_mount_busy(void)
{
    int value = __atomic_load_n(&phase, __ATOMIC_ACQUIRE);
    if (value >= MoveUpload && value <= MoveWait)
    {
        return 1;
    }
    uint64_t deadline = __atomic_load_n(&report_until, __ATOMIC_ACQUIRE);
    return deadline && clock_seconds() < deadline;
}


/* EN/RU: See mounted.h. / См. mounted.h. */
const char *dvm_migration_mount_project(const char *path)
{
    size_t size = session_path ? strlen(session_path) : 0;
    return size && !strncmp(path, session_path, size) && path[size] == '/' ? path + size : path;
}


/* EN: Start exactly one worker for an already negotiated mounted source role.
 * RU: Запустить одного работника для уже согласованной роли смонтированного источника. */
static int begin_move(int pid, const char *arguments)
{
    char *end;
    char name[DVM_NS_PATH_LIMIT];
    DVM_MigrationDisconnect policy;
    errno = 0;
    unsigned long sequence = strtoul(arguments + (*arguments == ' '), &end, 10);
    if (!dvm_migration_source_enabled || errno || arguments[0] != ' ' ||
        !isdigit((unsigned char)arguments[1]) || *end != ' ' ||
        !dvm_migration_target(end + 1, name, sizeof(name), &policy))
    {
        return 0;
    }
    pthread_mutex_lock(&session_lock);
    if (!session_client || dvm_migration_mount_busy())
    {
        pthread_mutex_unlock(&session_lock);
        return 0;
    }
    if (joinable)
    {
        pthread_join(worker, NULL);
        joinable = 0;
    }
    MountedMove *move = calloc(1, sizeof(*move));
    if (move)
    {
        move->client = session_client;
        move->pid = pid;
        move->sequence = sequence;
        move->disconnect = policy;
        strcpy(move->name, name);
        int size = snprintf(move->path, sizeof(move->path), "%s/%s/%s", session_path,
            STYX_LAUNCH_PROGRAMS, move->name);
        if (size > 0 && (size_t)size < sizeof(move->path) && pin_move(move))
        {
            __atomic_store_n(&phase, MoveUpload, __ATOMIC_RELEASE);
            if (!pthread_create(&worker, NULL, move_worker, move))
            {
                joinable = 1;
            }
            else
            {
                __atomic_store_n(&phase, MoveRefused, __ATOMIC_RELEASE);
            }
        }
        if (!joinable)
        {
            free_move(move, 0);
        }
    }
    int started = joinable;
    pthread_mutex_unlock(&session_lock);
    return started;
}


/* EN/RU: See mounted.h. / См. mounted.h. */
int dvm_migration_mount_command(const char *command, int pid, const char *arguments,
    char *output, size_t capacity)
{
    if (!strcmp(command, "migration-move"))
    {
        int ok = begin_move(pid, arguments);
        snprintf(output, capacity, "%s\n", ok ? "{\"ok\":true,\"accepted\":true}" :
            "{\"ok\":false,\"error\":\"mounted transfer requires this retained snapshot and a delegated slot\"}");
        return 1;
    }
    if (!strcmp(command, "migration-progress") && !pid && !*arguments)
    {
        static const char *const names[] = {"idle", "uploading", "preparing", "committing",
            "retiring", "waiting", "completed", "refused", "upload-refused", "route-refused",
            "view-refused", "grant-refused", "prepare-refused", "fence-refused", "destination-failed", "uncertain", "held"};
        int value = __atomic_load_n(&phase, __ATOMIC_ACQUIRE);
        snprintf(output, capacity, "{\"ok\":true,\"phase\":\"%s\"}\n", names[value]);
        return 1;
    }
    return 0;
}
