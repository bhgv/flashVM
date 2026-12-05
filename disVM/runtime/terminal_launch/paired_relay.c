/* Copyright (c) 2026 bhgv
 * EN: Keep copied terminal frames in a cut-local S-record stream with cancellable reads and writes.
 * RU: Удерживать кадры терминала в потоке S-записей остановки с отменяемым вводом-выводом.
 */
#include "paired_relay.h"
#include "disvm/ui_frame.h"
#include "flashvm/sstream.h"
#include "vfs/cancel.h"
#include "vfs/provider.h"
#include "channel_sync.h"
#include "paired_ui.h"
#include <stdlib.h>
#include <string.h>

#define FRAME_SIZE (DVM_UI_HEADER_SIZE + DVM_UI_TEXT_MAX) /* Maximum native presentation frame. */
#define WIRE_SIZE (FRAME_SIZE + 3U * FVM_SRECORD_INTEGER_MAX) /* Framing space for one complete record. */

enum
{
    RelayRead = 1U, /* Receiving fid, FlashVM to the moved Dis program. */
    RelayWrite = 2U /* Sending fid, the moved program to FlashVM. */
};


/* EN: The original controller and the private provider each own one reference.
 * RU: Исходный контроллер и приватный провайдер владеют отдельными ссылками. */
struct DvmPairedRelay
{
    FVM_PortSync *lock; /* Protects the two slots, phase and open directions. */
    unsigned refs; /* Provider, source and in-flight cancellation callbacks. */
    unsigned opened; /* Directions with an admitted open cursor. */
    int phase; /* Zero prepared, one forwarding, minus one closed. */
    unsigned char input[WIRE_SIZE]; /* Copied FlashVM event encoded as an S-record. */
    size_t input_size; /* Zero before the source has offered the next event. */
    size_t input_read; /* Confirmed prefix supplied to the exact receiving fid. */
    unsigned char output[WIRE_SIZE]; /* Validated Dis frame storage held by decoder. */
    FVM_SStream decoder; /* Receives fragments from the exact sending fid. */
    FVM_SRecord frame; /* Nonempty payload when one outbound frame is ready. */
};


/* EN: Each cursor owns its direction until clunk. The retained factory owns relay.
 * RU: Курсор владеет направлением до clunk. Удерживаемый провайдер владеет каналом. */
typedef struct RelayCursor
{
    DvmPairedRelay *relay; /* Borrowed from the owning provider. */
    unsigned direction; /* Exactly one permitted direction. */
} RelayCursor;


/* EN/RU: See paired_relay.h. / См. paired_relay.h. */
void dvm_paired_relay_release(DvmPairedRelay *relay)
{
    if (relay && __atomic_sub_fetch(&relay->refs, 1, __ATOMIC_ACQ_REL) == 0)
    {
        fvm_port_sync_destroy(relay->lock);
        free(relay);
    }
}


/* EN: Release the reference owned by a cancellation subscription.
 * RU: Снять ссылку подписки отмены. */
static void release_tap(void *state)
{
    dvm_paired_relay_release(state);
}


/* EN: Wake one or both VFS operations while the cancellation tap pins relay.
 * RU: Разбудить операции VFS, пока подписка отмены удерживает канал. */
static void wake_tap(void *state)
{
    DvmPairedRelay *relay = state;
    fvm_port_sync_lock(relay->lock);
    fvm_port_sync_signal_all(relay->lock);
    fvm_port_sync_unlock(relay->lock);
}


/* EN/RU: See paired_relay.h. / См. paired_relay.h. */
int dvm_paired_relay_admit(DvmPairedRelay *relay, int activate)
{
    fvm_port_sync_lock(relay->lock);
    int ready = relay->phase >= 0 && relay->opened == (RelayRead | RelayWrite);
    if (ready && activate)
    {
        relay->phase = 1;
        fvm_port_sync_signal_all(relay->lock);
    }
    fvm_port_sync_unlock(relay->lock);
    if (ready && activate)
    {
        dvm_paired_ui_wake();
    }
    return ready;
}


/* EN/RU: See paired_relay.h. / См. paired_relay.h. */
void dvm_paired_relay_stop(DvmPairedRelay *relay)
{
    fvm_port_sync_lock(relay->lock);
    relay->phase = -1;
    fvm_port_sync_signal_all(relay->lock);
    fvm_port_sync_unlock(relay->lock);
    dvm_paired_ui_wake();
}


/* EN: Check terminal status without consuming buffered frames.
 * RU: Прочитать состояние завершения без потребления кадров. */
int dvm_paired_relay_closed(DvmPairedRelay *relay)
{
    fvm_port_sync_lock(relay->lock);
    int closed = relay->phase < 0;
    fvm_port_sync_unlock(relay->lock);
    return closed;
}


/* EN: Begin cancellable native I/O, then wait with relay locked until the exact slot is ready.
 * RU: Начать отменяемый ввод-вывод и ждать под замком канала готовности нужного слота. */
static int wait_slot(DvmPairedRelay *relay, int writing, DVM_CancelTap **tap, DVM_IoResult *out)
{
    DVM_Cancel *cancel = dvm_cancel_current();
    if (cancel)
    {
        __atomic_add_fetch(&relay->refs, 1, __ATOMIC_RELAXED);
        *tap = dvm_cancel_subscribe(cancel, wake_tap, relay, release_tap);
        if (!*tap)
        {
            release_tap(relay);
            out->status = FVM_OUT_OF_MEMORY;
            out->stop = DVM_IO_FAILURE;
            return 0;
        }
    }
    fvm_port_sync_lock(relay->lock);
    while (relay->phase >= 0 && (!relay->phase || (writing ? relay->frame.size != 0 : !relay->input_size)) &&
        !dvm_cancel_requested(cancel))
    {
        fvm_port_sync_wait(relay->lock);
    }
    if (relay->phase > 0 && !dvm_cancel_requested(cancel))
    {
        return 1;
    }
    out->status = FVM_ERROR;
    out->stop = dvm_cancel_requested(cancel) ? DVM_IO_CANCELLED : DVM_IO_FAILURE;
    fvm_port_sync_unlock(relay->lock);
    dvm_cancel_unsubscribe(*tap);
    return 0;
}


/* EN: Emit a confirmed read prefix. Only the exact retained fid consumes it.
 * RU: Выдать подтверждённый префикс. Его потребляет только удержанный fid. */
static void read_relay(void *state, void *bytes, size_t size, DVM_IoResult *out)
{
    DvmPairedRelay *relay = ((RelayCursor *)state)->relay;
    DVM_CancelTap *tap = NULL;
    *out = (DVM_IoResult){.status = FVM_OK, .flags = DVM_IO_PREFIX};
    if (!size || !wait_slot(relay, 0, &tap, out))
    {
        return;
    }
    size_t remaining = relay->input_size - relay->input_read;
    out->count = remaining < size ? remaining : size;
    memcpy(bytes, relay->input + relay->input_read, out->count);
    relay->input_read += out->count;
    if (relay->input_read == relay->input_size)
    {
        relay->input_read = relay->input_size = 0;
        out->flags |= DVM_IO_RECORD;
    }
    fvm_port_sync_unlock(relay->lock);
    dvm_cancel_unsubscribe(tap);
    dvm_paired_ui_wake();
}


/* EN: Admit fragments until one validated terminal frame is ready, then stop at that boundary.
 * RU: Принять фрагменты до одного проверенного кадра и остановиться на его границе. */
static void write_relay(void *state, const void *bytes, size_t size, DVM_IoResult *out)
{
    DvmPairedRelay *relay = ((RelayCursor *)state)->relay;
    DVM_CancelTap *tap = NULL;
    *out = (DVM_IoResult){.status = FVM_OK, .flags = DVM_IO_PREFIX};
    if (!size || !wait_slot(relay, 1, &tap, out))
    {
        return;
    }
    FVM_SRecord record;
    size_t consumed = 0;
    FVM_SResult parsed = fvm_sstream_push(&relay->decoder, bytes, size, &record, &consumed);
    DVM_UIMessage checked;
    if (parsed == FVM_S_OK && record.tag == DVM_PAIRED_RELAY_TAG &&
        dvm_ui_frame_decode(record.payload, record.size, &checked) == FVM_OK)
    {
        relay->frame = record;
        out->count = consumed;
        out->flags |= DVM_IO_RECORD;
    }
    else if (parsed == FVM_S_MORE && consumed)
    {
        out->count = consumed;
    }
    else
    {
        out->status = FVM_ERROR;
        out->stop = DVM_IO_DENIED;
        relay->phase = -1;
        fvm_port_sync_signal_all(relay->lock);
    }
    fvm_port_sync_unlock(relay->lock);
    dvm_cancel_unsubscribe(tap);
    dvm_paired_ui_wake();
}


/* EN: Close this exact fid. A running relay cannot silently switch to another endpoint.
 * RU: Закрыть точный fid. Работающий канал не переключается на другой конец. */
static void close_relay(void *state)
{
    RelayCursor *cursor = state;
    DvmPairedRelay *relay = cursor->relay;
    fvm_port_sync_lock(relay->lock);
    relay->opened &= ~cursor->direction;
    if (relay->phase > 0)
    {
        relay->phase = -1;
        fvm_port_sync_signal_all(relay->lock);
    }
    fvm_port_sync_unlock(relay->lock);
    free(cursor);
    dvm_paired_ui_wake();
}

static const DVM_VfsOps receive_ops = {.read_chunk = read_relay, .close = close_relay}; /* Deferred read only. */
static const DVM_VfsOps send_ops = {.write_chunk = write_relay, .close = close_relay}; /* Confirmed write only. */


/* EN: Return the permitted operations for the grant root or its exact child name.
 * RU: Вернуть разрешённые операции корня выдачи либо по точному имени дочернего узла. */
static unsigned relay_permissions(const char *path)
{
    if (!strcmp(path, "."))
    {
        return FVM_ACCESS_READ | FVM_ACCESS_EXEC;
    }
    if (!strcmp(path, "recv"))
    {
        return FVM_ACCESS_READ;
    }
    return !strcmp(path, "send") ? FVM_ACCESS_WRITE : 0;
}


/* EN: Allow search on the directory so reverse Styx walks can resolve the two endpoints.
 * RU: Разрешить поиск в каталоге, чтобы обратный обход Styx нашёл оба канала. */
static FVM_Result relay_access(void *state, const char *path, unsigned access)
{
    (void)state;
    unsigned permissions = relay_permissions(path);
    return permissions && !(access & ~permissions) ? FVM_OK : FVM_NOT_FOUND;
}


/* EN: Publish metadata only for the grant root and its two known files.
 * RU: Выдать метаданные только для корня выдачи и двух известных файлов. */
static FVM_Result relay_info(void *state, const char *path, FVM_FileInfo *out)
{
    (void)state;
    int directory = !strcmp(path, ".");
    unsigned permissions = relay_permissions(path);
    if (!permissions)
    {
        return FVM_NOT_FOUND;
    }
    memset(out, 0, sizeof(*out));
    out->directory = directory;
    out->mode = (permissions << 6) | (permissions << 3) | permissions;
    strcpy(out->name, directory ? DVM_PAIRED_RELAY_NODE : path);
    return FVM_OK;
}


/* EN: Open one independent native cursor for the requested direction without awaiting activation.
 * RU: Открыть нативный курсор выбранного направления без ожидания запуска. */
static FVM_Result relay_open(void *state, const char *path, const char *mode, DVM_VfsHandle *out)
{
    DvmPairedRelay *relay = state;
    unsigned direction = !strcmp(path, "recv") && !strcmp(mode, "r") ? RelayRead :
        !strcmp(path, "send") && !strcmp(mode, "wo") ? RelayWrite : 0;
    if (!direction)
    {
        return FVM_ERROR;
    }
    RelayCursor *cursor = malloc(sizeof(*cursor));
    if (!cursor)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_port_sync_lock(relay->lock);
    int admitted = relay->phase == 0 && !(relay->opened & direction) &&
        !dvm_cancel_requested(dvm_cancel_current());
    if (admitted)
    {
        relay->opened |= direction;
    }
    fvm_port_sync_unlock(relay->lock);
    if (!admitted)
    {
        free(cursor);
        return FVM_ERROR;
    }
    *cursor = (RelayCursor){relay, direction};
    *out = (DVM_VfsHandle){.state = cursor, .ops = direction == RelayRead ? &receive_ops : &send_ops,
        .native_flags = DVM_VFS_CANCEL_DATA | DVM_VFS_CANCEL_CLOSE | DVM_VFS_DEFER_DATA};
    return FVM_OK;
}


/* EN: Seal the provider and release its independent reference after every cursor closes.
 * RU: Закрыть провайдер и снять его ссылку после освобождения всех курсоров. */
static void relay_destroy(void *state)
{
    dvm_paired_relay_stop(state);
    dvm_paired_relay_release(state);
}


/* EN/RU: See paired_relay.h. / См. paired_relay.h. */
DVM_Provider *dvm_paired_relay_create(DvmPairedRelay **out)
{
    static const DVM_ProviderOps ops = {.info = relay_info, .open = relay_open, .destroy = relay_destroy,
        .flags = DVM_PROVIDER_STABLE_BIND, .access = relay_access};
    *out = NULL;
    DvmPairedRelay *relay = calloc(1, sizeof(*relay));
    if (!relay || !(relay->lock = fvm_port_sync_create()))
    {
        free(relay);
        return NULL;
    }
    relay->refs = 1;
    fvm_sstream_init(&relay->decoder, relay->output, sizeof(relay->output), FRAME_SIZE + FVM_SRECORD_INTEGER_MAX);
    DVM_Provider *provider = dvm_provider_create_native(&ops, relay, NULL, 1, DVM_PROVIDER_CANCEL_PATH);
    if (!provider)
    {
        dvm_paired_relay_release(relay);
        return NULL;
    }
    relay->refs++;
    *out = relay;
    return provider;
}


/* EN/RU: See paired_relay.h. / См. paired_relay.h. */
int dvm_paired_relay_send(DvmPairedRelay *relay, const void *bytes, size_t size)
{
    DVM_UIMessage checked;
    if (dvm_ui_frame_decode(bytes, size, &checked) != FVM_OK)
    {
        return -1;
    }
    fvm_port_sync_lock(relay->lock);
    int sent = 0;
    if (relay->phase > 0 && !relay->input_size)
    {
        sent = fvm_srecord_write(DVM_PAIRED_RELAY_TAG, bytes, size, relay->input,
            sizeof(relay->input), &relay->input_size) == FVM_S_OK ? 1 : -1;
        fvm_port_sync_signal_all(relay->lock);
    }
    fvm_port_sync_unlock(relay->lock);
    return sent;
}


/* EN/RU: See paired_relay.h. / См. paired_relay.h. */
int dvm_paired_relay_recv(DvmPairedRelay *relay, void *bytes, size_t capacity, size_t *size)
{
    fvm_port_sync_lock(relay->lock);
    int got = relay->phase > 0 && relay->frame.size ? 1 : 0;
    if (got && capacity < relay->frame.size)
    {
        got = -1;
    }
    if (got > 0)
    {
        *size = relay->frame.size;
        memcpy(bytes, relay->frame.payload, *size);
        relay->frame = (FVM_SRecord){0};
        fvm_sstream_reset(&relay->decoder);
        fvm_port_sync_signal_all(relay->lock);
    }
    fvm_port_sync_unlock(relay->lock);
    return got;
}
