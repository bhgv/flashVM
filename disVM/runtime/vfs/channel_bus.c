/* Copyright (c) 2026 bhgv
 * EN: Bound and route UniBus channel messages by capability and open Styx fid.
 * RU: Ограничение и маршрутизация сообщений UniBus по полномочию и открытому fid Styx.
 */
#include "channel_bus.h"
#include "cancel.h"
#include "channel_sync.h"
#include "disvm/clock_port.h"
#include "../../native/terminal/call_record.h"
#include "../../native/terminal/scalar_record.h"
#include <stdlib.h>
#include <string.h>

typedef struct BusFid BusFid; /* One open protocol transaction. */

#define CHANNEL_ALT_WINDOW_MS 40U /* Source-side offer duration for mixed selections. */


/* EN: All shared state is native. The lock orders admission, close and replies.
 * RU: Общее состояние нативное. Мьютекс упорядочивает приём, закрытие и ответы. */
struct DVM_ChannelBus
{
    FVM_PortSync *lock; /* Exclusive access to fids and lifecycle state. */
    BusFid *head; /* Borrowed live fids, newest first. */
    uint64_t sequence; /* Last assigned request sequence. */
    DVM_ChannelSchema schemas[DVM_CHANNEL_BUS_SLOTS]; /* Types tied to the exact capability. */
    size_t count; /* Active capability count. */
    unsigned open; /* Bounded concurrent fids, including idle ones. */
    size_t holds; /* Lightweight read-only lease fids on field-only buses. */
    int live_fields; /* Admit checked field requests on this reverse route. */
    int grants; /* Provider lease admits typed reverse message capabilities. */
    int sealed; /* Caller has retired or cancelled this route. */
    int detached; /* The publisher released its local pin. */
};


/* EN: Provider ownership keeps bus alive until this cursor closes.
 * RU: Ссылка провайдера удерживает bus до закрытия курсора. */
struct BusFid
{
    DVM_ChannelBus *bus; /* Borrowed from the retained provider. */
    BusFid *next; /* Borrowed sibling, protected by lock. */
    DVM_ChannelOperation request; /* Sequence zero before the first accepted write. */
    size_t staged; /* Incoming bytes buffered before complete admission. */
    unsigned char reply[DVM_CHANNEL_BUS_WIRE]; /* Complete wire reply. */
    size_t size; /* Zero until completion. */
    size_t read; /* Number of reply bytes already returned. */
    int rejected; /* Bad framing poisons this fid. */
};


/* EN/RU: See channel_bus.h. / См. channel_bus.h. */
int dvm_channel_bus_write(uint32_t key, int recv, const void *element, size_t extent,
    unsigned char *bytes, size_t capacity, size_t *size)
{
    unsigned char identity[4] = {key >> 24, key >> 16, key >> 8, key};
    return key && (recv ? extent == 0 : extent != 0) &&
        fvm_srecord_write_pair(recv ? DVM_CHANNEL_BUS_RECV : DVM_CHANNEL_BUS_SEND,
            identity, sizeof(identity), element, extent, bytes, capacity, size) == FVM_S_OK;
}


#include "channel_bus_wire.inc"


/* EN: Stage one request per open fid. A refusal leaves the cursor untouched.
 * RU: Поставить один запрос на открытый fid. Отказ не меняет курсор. */
static void write_bus(void *state, const void *bytes, size_t size, DVM_IoResult *out)
{
    BusFid *fid = state;
    DVM_ChannelBus *bus = fid->bus;
    *out = (DVM_IoResult){.status = FVM_ERROR, .stop = DVM_IO_DENIED, .flags = DVM_IO_PREFIX};
    fvm_port_sync_lock(bus->lock);
    if (!bus->sealed && !fid->rejected && !fid->request.sequence && bus->sequence != UINT64_MAX &&
        size && size <= DVM_CHANNEL_BUS_WIRE - fid->staged &&
        !dvm_cancel_requested(dvm_cancel_current()))
    {
        memcpy(fid->request.bytes + fid->staged, bytes, size);
        fid->staged += size;
        FVM_SResult decoded = parse_request(bus, fid->staged, &fid->request);
        if (decoded == FVM_S_OK)
        {
            fid->request.sequence = ++bus->sequence;
        }
        else
        {
            fid->rejected = decoded != FVM_S_MORE || fid->staged == DVM_CHANNEL_BUS_WIRE;
        }
        if (!fid->rejected)
        {
            *out = (DVM_IoResult){.status = FVM_OK, .count = size, .flags = DVM_IO_PREFIX};
        }
    }
    fvm_port_sync_unlock(bus->lock);
}


/* EN: Return one complete reply; zero while waiting, error after retirement.
 * RU: Вернуть полный ответ, ноль в ожидании либо ошибку после отзыва. */
static void read_bus(void *state, void *bytes, size_t size, DVM_IoResult *out)
{
    BusFid *fid = state;
    DVM_ChannelBus *bus = fid->bus;
    *out = (DVM_IoResult){.status = FVM_OK, .flags = DVM_IO_PREFIX};
    fvm_port_sync_lock(bus->lock);
    if (dvm_cancel_requested(dvm_cancel_current()))
    {
        out->status = FVM_ERROR;
        out->stop = DVM_IO_CANCELLED;
    }
    else if (bus->sealed)
    {
        out->status = FVM_ERROR;
        out->stop = DVM_IO_CANCELLED;
    }
    else if (fid->rejected)
    {
        out->status = FVM_ERROR;
        out->stop = DVM_IO_DENIED;
    }
    else if (fid->size && fid->read == fid->size)
    {
        out->stop = DVM_IO_EOF;
    }
    else if (fid->size && size)
    {
        size_t left = fid->size - fid->read;
        out->count = size < left ? size : left;
        memcpy(bytes, fid->reply + fid->read, out->count);
        fid->read += out->count;
        if (fid->read == fid->size)
        {
            out->flags |= DVM_IO_RECORD;
        }
    }
    fvm_port_sync_unlock(bus->lock);
}


/* EN: Drop one exact fid and remove its unpublished operation if present.
 * RU: Снять точный fid вместе с его ожидающей операцией, если она есть. */
static void close_bus(void *state)
{
    BusFid *fid = state;
    DVM_ChannelBus *bus = fid->bus;
    fvm_port_sync_lock(bus->lock);
    BusFid **entry = &bus->head;
    while (*entry != fid)
    {
        entry = &(*entry)->next;
    }
    *entry = fid->next;
    bus->open--;
    fvm_port_sync_unlock(bus->lock);
    free(fid);
}


/* EN: A retained field lease is an empty file with no operation buffer.
 * RU: Удерживающий fid полей представляет пустой файл без буфера операции. */
static void read_hold(void *state, void *bytes, size_t size, DVM_IoResult *out)
{
    (void)state;
    (void)bytes;
    (void)size;
    *out = (DVM_IoResult){.status = FVM_OK, .stop = DVM_IO_EOF, .flags = DVM_IO_PREFIX};
}


/* EN: Return one lease pin from the Styx clunk or disconnect path.
 * RU: Снять одно удержание при clunk или отключении Styx. */
static void close_hold(void *state)
{
    DVM_ChannelBus *bus = state;
    fvm_port_sync_lock(bus->lock);
    bus->holds--;
    fvm_port_sync_unlock(bus->lock);
}


/* EN: Describe the only node of this native provider.
 * RU: Описать единственный узел этого нативного провайдера. */
static FVM_Result bus_info(void *state, const char *path, FVM_FileInfo *info)
{
    (void)state;
    if (strcmp(path, "."))
    {
        return FVM_NOT_FOUND;
    }
    memset(info, 0, sizeof(*info));
    strcpy(info->name, ".unibus");
    info->mode = 0666;
    return FVM_OK;
}


/* EN: Open one independent request/reply cursor on the borrowed live provider.
 * RU: Открыть независимый курсор запроса и ответа на заимствованном провайдере. */
static FVM_Result open_bus(void *state, const char *path, const char *mode, DVM_VfsHandle *out)
{
    static const DVM_VfsOps ops = {.read_chunk = read_bus, .write_chunk = write_bus,
        .close = close_bus}; /* Whole records, no seeking. */
    DVM_ChannelBus *bus = state;
    if (!strcmp(path, ".") && !strcmp(mode, "r"))
    {
        static const DVM_VfsOps hold_ops = {.read_chunk = read_hold, .close = close_hold};
        fvm_port_sync_lock(bus->lock);
        int held = !bus->sealed && !bus->count && bus->live_fields && bus->holds < SIZE_MAX;
        if (held)
        {
            bus->holds++;
        }
        fvm_port_sync_unlock(bus->lock);
        if (!held)
        {
            return FVM_ERROR;
        }
        *out = (DVM_VfsHandle){.state = bus, .ops = &hold_ops,
            .native_flags = DVM_VFS_CANCEL_DATA | DVM_VFS_CANCEL_CLOSE};
        return FVM_OK;
    }
    if (strcmp(path, ".") || strcmp(mode, "rw"))
    {
        return FVM_ERROR;
    }
    BusFid *fid = calloc(1, sizeof(*fid));
    if (!fid)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_port_sync_lock(bus->lock);
    int admitted = !bus->sealed && bus->open < DVM_CHANNEL_BUS_SLOTS * 2;
    if (admitted)
    {
        fid->bus = bus;
        fid->next = bus->head;
        bus->head = fid;
        bus->open++;
    }
    fvm_port_sync_unlock(bus->lock);
    if (!admitted)
    {
        free(fid);
        return FVM_ERROR;
    }
    *out = (DVM_VfsHandle){.state = fid, .ops = &ops,
        .native_flags = DVM_VFS_CANCEL_DATA | DVM_VFS_CANCEL_CLOSE};
    return FVM_OK;
}


/* EN: Release the bus after the provider and all its opened fids are gone.
 * RU: Освободить bus после провайдера и всех открытых fid. */
static void destroy_bus(void *state)
{
    DVM_ChannelBus *bus = state;
    fvm_port_sync_destroy(bus->lock);
    free(bus);
}


/* EN/RU: See channel_bus.h. / См. channel_bus.h. */
void dvm_channel_bus_allow_live_fields(DVM_ChannelBus *bus)
{
    bus->live_fields = 1;
}


/* EN/RU: See channel_bus.h. / См. channel_bus.h. */
void dvm_channel_bus_detach(DVM_ChannelBus *bus)
{
    fvm_port_sync_lock(bus->lock);
    bus->detached = 1;
    fvm_port_sync_unlock(bus->lock);
}


/* EN/RU: See channel_bus.h. / См. channel_bus.h. */
int dvm_channel_bus_drained(DVM_ChannelBus *bus)
{
    fvm_port_sync_lock(bus->lock);
    int done = bus->detached && !bus->open && !bus->holds;
    if (done)
    {
        bus->sealed = 1;
    }
    fvm_port_sync_unlock(bus->lock);
    return done;
}


/* EN/RU: See channel_bus.h. / См. channel_bus.h. */
DVM_Provider *dvm_channel_bus_create(const DVM_ChannelSchema *schemas, size_t count, DVM_ChannelBus **out)
{
    static const DVM_ProviderOps ops = {.info = bus_info, .open = open_bus,
        .destroy = destroy_bus, .flags = DVM_PROVIDER_STABLE_BIND}; /* Virtual .unibus file. */
    *out = NULL;
    DVM_ChannelBus *bus = (!count || schemas) && count <= DVM_CHANNEL_BUS_SLOTS ? calloc(1, sizeof(*bus)) : NULL;
    if (!bus || !(bus->lock = fvm_port_sync_create()))
    {
        free(bus);
        return NULL;
    }
    if (count)
    {
        memcpy(bus->schemas, schemas, count * sizeof(*schemas));
    }
    bus->count = count;
    DVM_Provider *provider = dvm_provider_create_native(&ops, bus, NULL, 1,
        DVM_PROVIDER_CANCEL_PATH | DVM_PROVIDER_CANCEL_CAPTURE);
    if (!provider)
    {
        destroy_bus(bus);
        return NULL;
    }
    *out = bus;
    return provider;
}


/* EN/RU: See channel_bus.h. / См. channel_bus.h. */
void dvm_channel_bus_allow_grants(DVM_ChannelBus *bus)
{
    bus->grants = 1;
}


/* EN/RU: See channel_bus.h. / См. channel_bus.h. */
int dvm_channel_bus_extend(DVM_ChannelBus *bus, const DVM_ChannelSchema *schemas, size_t count)
{
    fvm_port_sync_lock(bus->lock);
    int valid = !bus->sealed && count <= DVM_CHANNEL_BUS_SLOTS - bus->count;
    if (valid)
    {
        memcpy(bus->schemas + bus->count, schemas, count * sizeof(*schemas));
        bus->count += count;
    }
    fvm_port_sync_unlock(bus->lock);
    return valid;
}


/* EN/RU: See channel_bus.h. / См. channel_bus.h. */
int dvm_channel_bus_next(DVM_ChannelBus *bus, uint64_t after, DVM_ChannelOperation *operation)
{
    uint64_t selected = 0;
    BusFid *pending = NULL;
    fvm_port_sync_lock(bus->lock);
    for (BusFid *fid = bus->sealed ? NULL : bus->head; fid; fid = fid->next)
    {
        uint64_t sequence = fid->request.sequence;
        if (sequence > after && (!selected || sequence < selected) && !fid->size)
        {
            selected = sequence;
            pending = fid;
        }
    }
    if (pending)
    {
        memcpy(operation, &pending->request, offsetof(DVM_ChannelOperation, bytes) + pending->request.extent);
    }
    fvm_port_sync_unlock(bus->lock);
    return selected != 0;
}


/* EN/RU: See channel_bus.h. / См. channel_bus.h. */
int dvm_channel_bus_pending(DVM_ChannelBus *bus, uint64_t sequence)
{
    fvm_port_sync_lock(bus->lock);
    int pending = 0;
    for (BusFid *fid = bus->sealed ? NULL : bus->head; fid; fid = fid->next)
    {
        if (fid->request.sequence == sequence && !fid->size)
        {
            pending = 1;
            break;
        }
    }
    fvm_port_sync_unlock(bus->lock);
    return pending;
}


#include "channel_bus_pair.inc"


/* EN/RU: See channel_bus.h. / См. channel_bus.h. */
void dvm_channel_bus_finish(DVM_ChannelBus *bus, const DVM_ChannelOperation *operation,
    int success, int64_t value, unsigned selected, const void *element, size_t size)
{
    fvm_port_sync_lock(bus->lock);
    for (BusFid *fid = bus->sealed ? NULL : bus->head; fid; fid = fid->next)
    {
        if (fid->request.sequence == operation->sequence && !fid->size)
        {
            fid->size = stage_bus_reply(fid, success, value, selected, element, size);
            if (!fid->size)
            {
                fid->size = stage_bus_reply(fid, 0, 0, 0, NULL, 0);
            }
            break;
        }
    }
    fvm_port_sync_unlock(bus->lock);
}


/* EN/RU: See channel_bus.h. / См. channel_bus.h. */
void dvm_channel_bus_seal(DVM_ChannelBus *bus)
{
    if (bus)
    {
        fvm_port_sync_lock(bus->lock);
        bus->sealed = 1;
        fvm_port_sync_unlock(bus->lock);
    }
}
