/* Copyright (c) 2026 bhgv
 * EN: Serve the named-channel protocol on one private DisVM VFS node.
 * RU: Обслуживать протокол имён каналов на закрытом узле VFS DisVM.
 */
#include "named_channels.h"
#include "named_wait.h"
#include "styxrpc/diagnostics.h"
#include "styxrpc/named_cell.h"
#include "cancel.h"
#include "entropy.h"
#include "debugger/migration_source.h"
#include <inttypes.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct NamedCursor
{
    StyxRpcNamedEndpoint *endpoint; /* Owned registration and wire framing state. */
    long position;                  /* Exact current offset on this descriptor. */
    int receiving;                  /* The submitted command waits for a new frame. */
    int polling;                    /* Return an empty read while a reply prefix is pending. */
} NamedCursor;


/* EN: Own a condition shared by registry readiness and the native stop tap.
 * RU: Удерживать условие, общее для готовности реестра и подписки на отмену. */
typedef struct NamedWake
{
    pthread_mutex_t lock;   /* Serializes only the wake flag. */
    pthread_cond_t changed; /* The current native read parks here. */
    int signalled;          /* Sticky until this read returns. */
} NamedWake;


/* EN: Deliver a native wake without entering guest code or the registry.
 * RU: Разбудить нативное чтение без входа в гостя или реестр. */
static void signal_wait(void *state)
{
    NamedWake *wake = state;
    pthread_mutex_lock(&wake->lock);
    wake->signalled = 1;
    pthread_cond_signal(&wake->changed);
    pthread_mutex_unlock(&wake->lock);
}


/* EN: Consume the wait after detaching it and after all stop callbacks.
 * RU: Освободить ожидание после снятия подписки и завершения колбэков отмены. */
static void drop_wait(void *state)
{
    NamedWake *wake = state;
    pthread_cond_destroy(&wake->changed);
    pthread_mutex_destroy(&wake->lock);
    free(wake);
}


/* EN: Park the exact command until pairing, cancellation or a safe migration pause.
 * RU: Приостановить точную команду до пары, отмены либо безопасной паузы для переноса. */
static FVM_Result wait_reply(NamedCursor *cursor, DVM_Cancel *cancel, int *paused)
{
    NamedWake *wake = calloc(1, sizeof(*wake));
    if (!wake || pthread_mutex_init(&wake->lock, NULL))
    {
        free(wake);
        return FVM_OUT_OF_MEMORY;
    }
    if (pthread_cond_init(&wake->changed, NULL))
    {
        pthread_mutex_destroy(&wake->lock);
        free(wake);
        return FVM_OUT_OF_MEMORY;
    }
    DVM_CancelTap *tap = cancel ? dvm_cancel_subscribe(cancel, signal_wait, wake, drop_wait) : NULL;
    if (cancel && !tap)
    {
        drop_wait(wake);
        return FVM_OUT_OF_MEMORY;
    }
    if (cursor->receiving && !cursor->position)
    {
        dvm_debug_migration_interruptible(cancel);
    }
    styxrpc_named_listen(cursor->endpoint, signal_wait, wake);
    pthread_mutex_lock(&wake->lock);
    int error = 0;
    while (!wake->signalled && !error)
    {
        error = pthread_cond_wait(&wake->changed, &wake->lock);
    }
    pthread_mutex_unlock(&wake->lock);
    int stopped = dvm_cancel_requested(cancel);
    *paused = dvm_debug_migration_interrupted(cancel) && stopped && !error;
    styxrpc_named_unlisten(cursor->endpoint, error || (stopped && !*paused));
    if (tap)
    {
        dvm_cancel_unsubscribe(tap);
    }
    else
    {
        drop_wait(wake);
    }
    return error || stopped ? FVM_ERROR : FVM_OK;
}


/* EN: Describe the private service file or its explicitly exposed polling view.
 * RU: Описать закрытый служебный файл либо явно выданный вариант с опросом. */
static FVM_Result info(void *state, const char *path, FVM_FileInfo *output)
{
    (void)state;
    if (strcmp(path, ".") && strcmp(path, DVM_NAMED_POLL))
    {
        return FVM_NOT_FOUND;
    }
    memset(output, 0, sizeof(*output));
    strcpy(output->name, STYXRPC_NAMED_SERVICE);
    output->mode = 0666;
    return FVM_OK;
}


/* EN: Authorize read/write on the private control node.
 * RU: Разрешить чтение и запись служебного узла. */
static FVM_Result access(void *state, const char *path, unsigned requested)
{
    (void)state;
    return (!strcmp(path, ".") || !strcmp(path, DVM_NAMED_POLL)) &&
        !(requested & FVM_ACCESS_EXEC) ? FVM_OK : FVM_NOT_FOUND;
}


/* EN: Describe an open control fid as the same immutable service file.
 * RU: Описать открытый управляющий fid как тот же постоянный служебный файл. */
static FVM_Result cursor_info(void *state, FVM_FileInfo *output)
{
    return info(state, ".", output);
}


/* EN: Read one fragment. The polling view keeps an unfulfilled receive queued and returns zero.
 * RU: Прочитать фрагмент. При опросе оставить ожидающий приём в очереди и вернуть ноль. */
static FVM_Result cursor_read(void *state, void *bytes, size_t size, size_t *used)
{
    NamedCursor *cursor = state;
    DVM_Cancel *cancel = dvm_cancel_current();
    *used = 0;
    if (dvm_cancel_requested(cancel))
    {
        styxrpc_named_unlisten(cursor->endpoint, 1);
        return FVM_ERROR;
    }
    if (!styxrpc_named_reply(cursor->endpoint, cursor->position, bytes, size, used))
    {
        return FVM_ERROR;
    }
    int poll_reply = cursor->polling && cursor->receiving && !cursor->position;
    if (!*used && size && !poll_reply)
    {
        int paused = 0;
        FVM_Result status = wait_reply(cursor, cancel, &paused);
        if (paused)
        {
            return FVM_OK;
        }
        if (status != FVM_OK)
        {
            styxrpc_named_unlisten(cursor->endpoint, 1);
            return status;
        }
        if (!styxrpc_named_reply(cursor->endpoint, cursor->position, bytes, size, used))
        {
            return FVM_ERROR;
        }
    }
    cursor->position += (long)*used;
    return FVM_OK;
}


/* EN: Stage bytes at this offset or reject without acknowledging the fragment.
 * RU: Подготовить байты по смещению либо отклонить фрагмент без подтверждения. */
static FVM_Result cursor_write(void *state, const void *bytes, size_t size)
{
    NamedCursor *cursor = state;
    if (dvm_cancel_requested(dvm_cancel_current()) ||
        !styxrpc_named_submit(cursor->endpoint, cursor->position, bytes, size))
    {
        return FVM_ERROR;
    }
    if (!cursor->position && size)
    {
        cursor->receiving = *(const unsigned char *)bytes == STYXRPC_NAMED_READ;
    }
    cursor->position += (long)size;
    return FVM_OK;
}


/* EN: Expose precise read and cancellation outcomes without advancing on failure.
 * RU: Выдать точный исход чтения и отмены без продвижения при отказе. */
static void read_chunk(void *state, void *bytes, size_t size, DVM_IoResult *result)
{
    *result = (DVM_IoResult){.flags = DVM_IO_PREFIX};
    result->status = cursor_read(state, bytes, size, &result->count);
    result->stop = result->status == FVM_OK ? DVM_IO_NONE :
        dvm_cancel_requested(dvm_cancel_current()) ? DVM_IO_CANCELLED : DVM_IO_FAILURE;
}


/* EN: Expose the confirmed byte count for one staged command fragment.
 * RU: Выдать подтверждённое число байтов принятого фрагмента команды. */
static void write_chunk(void *state, const void *bytes, size_t size, DVM_IoResult *result)
{
    *result = (DVM_IoResult){.flags = DVM_IO_PREFIX};
    result->status = cursor_write(state, bytes, size);
    result->count = result->status == FVM_OK ? size : 0;
    result->stop = result->status == FVM_OK ? DVM_IO_NONE :
        dvm_cancel_requested(dvm_cancel_current()) ? DVM_IO_CANCELLED : DVM_IO_FAILURE;
}


/* EN: Select an absolute protocol position for one command or reply.
 * RU: Выбрать абсолютное смещение в текущей команде или ответе. */
static FVM_Result cursor_seek(void *state, long offset, int origin, long *out)
{
    NamedCursor *cursor = state;
    if (origin != FVM_FILE_SEEK_START || offset < 0 || offset > STYXRPC_NAMED_RECORD_MAX + STYXRPC_NAMED_HEADER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    cursor->position = offset;
    *out = offset;
    return FVM_OK;
}


/* EN: Drop one endpoint and retire its reservation if it is the last participant.
 * RU: Закрыть участника и снять резерв имени, если других участников нет. */
static void cursor_close(void *state)
{
    NamedCursor *cursor = state;
    styxrpc_named_retire(cursor->endpoint);
    free(cursor);
}


/* EN: Transfer a fresh private control cursor when opened for both directions.
 * RU: Передать новый частный управляющий курсор при открытии в обе стороны. */
static FVM_Result open_control(void *state, const char *path, const char *mode, DVM_VfsHandle *out)
{
    static const DVM_VfsOps ops = {.info = cursor_info, .read = cursor_read,
        .write = cursor_write, .seek = cursor_seek, .close = cursor_close,
        .read_chunk = read_chunk, .write_chunk = write_chunk};
    int polling = !strcmp(path, DVM_NAMED_POLL);
    if ((!polling && strcmp(path, ".")) || (strcmp(mode, "rwo") && strcmp(mode, "rw")))
    {
        return FVM_UNSUPPORTED;
    }
    NamedCursor *cursor = calloc(1, sizeof(*cursor));
    if (!cursor || !(cursor->endpoint = styxrpc_named_endpoint(state)))
    {
        free(cursor);
        return FVM_OUT_OF_MEMORY;
    }
    cursor->polling = polling;
    *out = (DVM_VfsHandle){.ops = &ops, .state = cursor,
        .native_flags = DVM_VFS_CANCEL_DATA | DVM_VFS_CANCEL_INFO | DVM_VFS_CANCEL_SEEK | DVM_VFS_CANCEL_CLOSE |
            DVM_VFS_DEFER_DATA};
    return FVM_OK;
}


/* EN: Read current names through the guest's namespace without changing its cwd.
 * RU: Проверить текущие имена в пространстве гостя независимо от его cwd. */
static FVM_Result lookup(DVM_Namespace *group, const char *path, unsigned requested, FVM_FileInfo *output)
{
    DVM_ResourcePlan plan;
    if (!dvm_resource_plan(group, path, 0, &plan))
    {
        return FVM_ERROR;
    }
    plan.absence_only = 1;
    FVM_Result status = dvm_resource_info(&plan, output);
    if (status == FVM_OK && requested)
    {
        if (plan.provider)
        {
            status = dvm_provider_access(plan.provider, plan.relative, requested);
        }
        else
        {
            status = plan.anchor ? fvm_port_anchor_access_at(dvm_anchor_port(plan.anchor), plan.relative,
                requested) : FVM_UNSUPPORTED;
        }
    }
    dvm_resource_close(&plan);
    return status;
}


/* EN: Deny ordinary file I/O to a name reserved for rendezvous.
 * RU: Запретить обычный файловый доступ по зарезервированному имени. */
static FVM_Result refuse_file(void *state, const char *path, const char *mode, DVM_VfsHandle *out)
{
    (void)state;
    (void)path;
    (void)mode;
    (void)out;
    return FVM_UNSUPPORTED;
}


/* EN: A reserved name has service metadata, with no ordinary permissions.
 * RU: У зарезервированного имени служебные метаданные без обычных прав. */
static FVM_Result marker_info(void *state, const char *path, FVM_FileInfo *out)
{
    FVM_Result result = info(state, path, out);
    if (result == FVM_OK)
    {
        out->mode = 0;
    }
    return result;
}


/* EN: No state belongs to a name marker.
 * RU: У метки имени нет собственного состояния. */
static void drop_marker(void *state)
{
    (void)state;
}


/* EN: Atomically reserve a missing VFS name at the checked namespace revision.
 * RU: Зарезервировать свободное имя на проверенной ревизии VFS. */
static uint64_t claim(void *state, const char *path)
{
    static const DVM_ProviderOps marker_ops = {.info = marker_info, .open = refuse_file,
        .destroy = drop_marker};
    DVM_Namespace *group = state;
    char parent[STYXRPC_VFS_PATH_MAX];
    size_t length = (size_t)(strrchr(path, '/') - path);
    if (!length)
    {
        length = 1;
    }
    memcpy(parent, path, length);
    parent[length] = 0;
    DVM_NamespacePlan target;
    FVM_FileInfo entry;
    if (!dvm_namespace_plan(group, path, &target) ||
        lookup(group, parent, FVM_ACCESS_WRITE | FVM_ACCESS_EXEC, &entry) != FVM_OK || !entry.directory ||
        lookup(group, path, 0, &entry) != FVM_NOT_FOUND)
    {
        return 0;
    }
    DVM_Provider *marker = dvm_provider_create(&marker_ops, NULL);
    uint64_t id = 0;
    if (marker)
    {
        dvm_namespace_mount_provider_id(group, &target, marker, "/styx-rpc-channel", &id);
        dvm_provider_release(marker);
    }
    return id;
}


/* EN: Reuse the channel only while its exact layer is the current VFS selection.
 * RU: Использовать канал, пока его точный слой остаётся выбранным в VFS. */
static int visible(void *state, const char *path, uint64_t id)
{
    DVM_ResourcePlan plan;
    if (!dvm_resource_plan(state, path, 0, &plan))
    {
        return 0;
    }
    int same = plan.layer_id == id;
    dvm_resource_close(&plan);
    return same;
}


/* EN: Remove only this channel's exact binding, retrying a stale namespace snapshot.
 * RU: Снять только точную привязку канала, повторяя проверку устаревшей ревизии. */
static void unclaim(void *state, const char *path, uint64_t id)
{
    DVM_NamespacePlan target;
    DVM_Namespace *group = state;
    while (dvm_namespace_plan(group, path, &target) && !dvm_namespace_unmount_layer(group, &target, id))
    {
    }
}


/* EN: Dispose after the namespace and its retained cursors release the provider.
 * RU: Освободить после снятия ссылок пространства имён и открытых курсоров. */
static void destroy(void *state)
{
    StyxRpcNamedDiagnostics stats;
    if (styxrpc_named_diagnostics_read(state, &stats))
    {
        fprintf(stderr, "NATIVESTYXRPC_NAMED engine=disvm names=%zu participants=%zu queued_frames=%zu"
            " waiting_senders=%zu waiting_receivers=%zu cells=%zu cell_holds=%zu carrier_tickets=%zu"
            " requests=%" PRIu64 " rejected=%" PRIu64 " sends=%" PRIu64 " receives=%" PRIu64
            " sent_bytes=%" PRIu64 " received_bytes=%" PRIu64 " abandoned=%" PRIu64
            " send_wait_samples=%" PRIu64 " send_wait_ns=%" PRIu64 " send_wait_max_ns=%" PRIu64
            " recv_wait_samples=%" PRIu64 " recv_wait_ns=%" PRIu64 " recv_wait_max_ns=%" PRIu64 "\n",
            stats.names, stats.participants, stats.queued_frames, stats.waiting_senders, stats.waiting_receivers,
            stats.cells, stats.cell_holds, stats.carrier_tickets, stats.requests, stats.rejected, stats.sends,
            stats.receives, stats.sent_bytes, stats.received_bytes, stats.abandoned, stats.send_wait.samples,
            stats.send_wait.total_ns, stats.send_wait.max_ns, stats.recv_wait.samples, stats.recv_wait.total_ns,
            stats.recv_wait.max_ns);
    }
    styxrpc_named_destroy(state);
}


/* EN: Fill the issuing session's capability nonce using host entropy.
 * RU: Заполнить nonce полномочия выдавшей сессии системной энтропией. */
static int entropy(void *state, unsigned char *bytes, size_t size)
{
    (void)state;
    return dvm_terminal_entropy(bytes, size);
}


/* EN/RU: See named_channels.h. / См. named_channels.h. */
DVM_Provider *dvm_named_channels_provider(DVM_Namespace *group)
{
    static const DVM_ProviderOps ops = {.info = info, .open = open_control, .destroy = destroy, .access = access};
    StyxRpcNamedRegistry *registry = group ? styxrpc_named_registry(claim, visible, unclaim, group) :
        styxrpc_named_registry(NULL, NULL, NULL, NULL);
    DVM_Provider *provider = styxrpc_named_cells_enable(registry, entropy, NULL) ? dvm_provider_create(&ops, registry) : NULL;
    if (!provider)
    {
        styxrpc_named_destroy(registry);
        return NULL;
    }
    const char *profile = getenv(STYXRPC_DIAGNOSTICS_ENV);
    if (profile && !strcmp(profile, "1"))
    {
        styxrpc_named_diagnostics_enable(registry);
    }
    return provider;
}


/* EN/RU: See named_channels.h. / См. named_channels.h. */
int dvm_named_channels_install(DVM_Namespace *group)
{
    DVM_Provider *provider = dvm_named_channels_provider(group);
    DVM_NamespacePlan target;
    int mounted = provider && dvm_namespace_plan(group, "/" STYXRPC_NAMED_SERVICE, &target) &&
        dvm_namespace_mount_provider(group, &target, provider, "/styx-rpc-channels") == 1;
    dvm_provider_release(provider);
    return mounted;
}
