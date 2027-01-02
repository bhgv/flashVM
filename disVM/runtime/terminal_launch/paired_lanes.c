/* Copyright (c) 2026 bhgv
 * EN: Drive an opt-in mounted mixed exchange on a native owner, using adaptive UniBus lanes.
 * RU: Обслуживать дополнительный порт смешанных сообщений отдельным нативным владельцем.
 */
#include "paired_lanes.h"
#include "paired_lanes_config.h"
#include "exchange_record.h"
#include "styxrpc/named_srecord.h"
#include <errno.h>
#include <openssl/crypto.h>
#include <poll.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/eventfd.h>
#include <time.h>
#include <unistd.h>

#define DVM_LANES_BATCH_RECORDS 32U /* Records per short control burst. / Записи пакета. */
#define DVM_LANES_HIGH_BYTES (STYXRPC_MESSAGE_PAYLOAD_MAX / 2U) /* Byte trigger, not transfer limit. / Порог байтов. */
#define DVM_LANES_HIGH_RECORDS 8U   /* Count trigger. / Порог количества. */
#define DVM_LANES_HIGH_RTT_MS 30U   /* Base round-trip trigger. / Порог RTT. */
#define DVM_LANES_PROBE_MS 250U    /* Rate of base probes under load. / Частота замеров. */
#define DVM_LANES_RETRY_MS 500U    /* Cooldown of a rejected tag. / Пауза отказавшего тега. */
#define DVM_LANES_IDLE_MS 3000     /* TCP inactivity budget. / Тайм-аут простоя. */
#define DVM_LANES_COPY_RECORDS 1024U /* Bound native queue nodes. / Бюджет записей. */
#define DVM_LANES_GATHER_MS 2U     /* Short coalescing wait for a sparse burst. / Ожидание пакета. */

typedef struct DvmLaneRecord
{
    struct DvmLaneRecord *next; /* Native linked queue. / Следующий узел очереди. */
    size_t size;                /* Exact wire bytes. / Размер записи. */
    uint32_t tag;               /* Selected ordered stream. / Логический поток. */
    unsigned char data[];       /* Private immutable S-record. / Копия S-записи. */
} DvmLaneRecord;

struct DvmPairedLanes
{
    StyxRpcMessagePort *port;     /* Owned by the worker after startup. / Порт работника. */
    StyxRpcMessageLanes *lanes;   /* Worker-owned controller. / Контроллер работника. */
    StyxRpcExchange *received;    /* Locked native inbound mailbox. / Входная очередь. */
    DvmLaneRecord *head;         /* Locked staged outbound FIFO. / Исходящая очередь. */
    DvmLaneRecord **tail;        /* Outbound queue link. / Хвост исходящей очереди. */
    size_t queued_bytes;        /* Bytes held before scheduler admission. / Байты перед планировщиком. */
    unsigned queued_records;    /* Nodes held before scheduler admission. / Записи перед планировщиком. */
    uint32_t *tags;              /* Copied configured routing tags. / Разрешённые теги. */
    size_t tag_count;           /* Number of routing tags. / Число тегов. */
    pthread_t owner;            /* Sole SDK owner after open. / Владелец SDK. */
    pthread_mutex_t lock;       /* Protects the two copied mailboxes. / Мьютекс очередей. */
    int wake;                   /* Eventfd signalled by local senders and SDK workers. / Сигнал. */
    int started;                /* Owner can be joined. / Работник запущен. */
    int stopping;               /* Atomic terminal retirement. / Атомарное завершение. */
    int failed;                 /* Protected terminal error. / Признак сбоя. */
    int gathering;              /* The queued burst's first owner observation. / Сбор пакета. */
    uint64_t gather_from;       /* Monotonic beginning of burst collection. / Начало сбора. */
};


/* EN: Wake the owner from a worker or guest without taking its mailbox lock.
 * RU: Разбудить владельца из работника или гостя без мьютекса очереди. */
static void notify(void *context)
{
    DvmPairedLanes *owner = context;
    while (eventfd_write(owner->wake, 1) < 0 && errno == EINTR)
    {
    }
}


/* EN: Check complete wire bytes and choose the declared tag or the common ordered stream.
 * RU: Проверить точную S-запись и выбрать объявленный тег либо общий поток. */
static uint32_t route(const DvmPairedLanes *owner, const void *bytes, size_t size)
{
    FVM_SUnified record;
    if (!styxrpc_named_srecord_read(bytes, size, &record))
    {
        return 0;
    }
    for (size_t i = 1; i < owner->tag_count; ++i)
    {
        if (owner->tags[i] == record.tag)
        {
            return owner->tags[i];
        }
    }
    return DVM_LANES_DEFAULT_TAG;
}


/* EN: Admit checked wire bytes only into their configured stream. Called by the locked owner.
 * RU: Принять проверенную запись только в назначенном потоке под мьютексом владельца. */
static int receive(void *context, uint32_t tag, uint64_t ordinal, const void *bytes, size_t size)
{
    DvmPairedLanes *owner = context;
    (void)ordinal;
    return tag == route(owner, bytes, size) && styxrpc_exchange_accept(owner->received, bytes, size);
}


/* EN: Release the first staged outbound record after SDK admission or retirement.
 * RU: Удалить первую исходящую запись после допуска SDK или при закрытии. */
static void pop(DvmPairedLanes *owner)
{
    DvmLaneRecord *record = owner->head;
    owner->head = record->next;
    if (!owner->head)
    {
        owner->tail = &owner->head;
    }
    owner->queued_bytes -= record->size;
    --owner->queued_records;
    free(record);
}


/* EN: Move a copied burst into the SDK, then drive ready wire data and timers.
 * RU: Передать копии пакета в SDK и обслужить готовый ввод-вывод и таймеры. */
static int drive(DvmPairedLanes *owner, uint64_t now, int *progress, int *delay)
{
    if (owner->head && !owner->gathering)
    {
        owner->gathering = 1;
        owner->gather_from = now;
    }
    int batching = owner->gathering && now - owner->gather_from < DVM_LANES_GATHER_MS &&
        owner->queued_records < DVM_LANES_HIGH_RECORDS;
    if (batching)
    {
        *delay = (int)(DVM_LANES_GATHER_MS - (now - owner->gather_from));
    }
    while (owner->head && !batching)
    {
        DvmLaneRecord *record = owner->head;
        StyxRpcStatus queued = styxrpc_message_lanes_send(owner->lanes, record->tag, record->data, record->size, now);
        if (queued == STYXRPC_MORE)
        {
            break;
        }
        if (queued != STYXRPC_OK)
        {
            return 0;
        }
        pop(owner);
        *progress = 1;
    }
    if (!owner->head)
    {
        owner->gathering = 0;
    }
    if (styxrpc_exchange_high(owner->received, DVM_LANES_COPY_BYTES, DVM_LANES_COPY_RECORDS))
    {
        return styxrpc_messages_flush(owner->port) != STYXRPC_INVALID;
    }
    StyxRpcStatus input = styxrpc_messages_pump(owner->port);
    StyxRpcStatus step = input == STYXRPC_INVALID ? input :
        styxrpc_message_lanes_step(owner->lanes, owner->port, now);
    *progress |= input == STYXRPC_OK || step == STYXRPC_OK;
    int deadline = styxrpc_message_lanes_next_delay(owner->lanes, now);
    if (deadline >= 0 && (*delay < 0 || deadline < *delay))
    {
        *delay = deadline;
    }
    return step != STYXRPC_INVALID && styxrpc_messages_flush(owner->port) != STYXRPC_INVALID;
}


/* EN: Operate the mounted port on its native thread and clunk it before exit.
 * RU: Обслуживать порт в нативном потоке и закрыть его до выхода. */
static void *run(void *context)
{
    DvmPairedLanes *owner = context;
    int good = 1;
    while (good && !__atomic_load_n(&owner->stopping, __ATOMIC_ACQUIRE))
    {
        int progress = 0;
        int delay = -1;
        struct timespec time;
        pthread_mutex_lock(&owner->lock);
        good = !clock_gettime(CLOCK_MONOTONIC, &time) &&
            drive(owner, (uint64_t)time.tv_sec * 1000U + (uint64_t)time.tv_nsec / 1000000U, &progress, &delay);
        owner->failed = !good;
        pthread_mutex_unlock(&owner->lock);
        if (good && !progress)
        {
            struct pollfd ready = {.fd = owner->wake, .events = POLLIN};
            int waited = poll(&ready, 1, delay);
            if (waited > 0 && (ready.revents & POLLIN))
            {
                eventfd_t sample;
                eventfd_read(owner->wake, &sample);
            }
            else if ((waited < 0 && errno != EINTR) ||
                     (waited > 0 && (ready.revents & (POLLERR | POLLHUP | POLLNVAL))))
            {
                pthread_mutex_lock(&owner->lock);
                owner->failed = 1;
                pthread_mutex_unlock(&owner->lock);
                good = 0;
            }
        }
    }
    styxrpc_messages_close(owner->port);
    owner->port = NULL;
    return NULL;
}


/* EN: Reserve space for one transport turn and the reorder window of each active tag.
 * RU: Зарезервировать место на такт транспорта и окно каждого активного тега. */
static StyxRpcExchange *inbox(size_t slots)
{
    if (slots > (SIZE_MAX / STYXRPC_MESSAGE_PAYLOAD_MAX - 6) / DVM_LANES_BATCH_RECORDS)
    {
        return NULL;
    }
    size_t frames = DVM_LANES_BATCH_RECORDS * slots;
    size_t bytes = (frames + 6) * STYXRPC_MESSAGE_PAYLOAD_MAX;
    size_t records = DVM_LANES_COPY_RECORDS + 4U * STYXRPC_MESSAGE_PAYLOAD_MAX + frames;
    return styxrpc_exchange_create_bounded(bytes, records);
}


/* EN/RU: See paired_lanes.h. / См. paired_lanes.h. */
DvmPairedLanes *dvm_paired_lanes_open(struct StyxClient *client)
{
    if (!client)
    {
        return NULL;
    }
    DvmPairedLanes *owner = calloc(1, sizeof(*owner));
    if (!owner)
    {
        return NULL;
    }
    if (pthread_mutex_init(&owner->lock, NULL))
    {
        free(owner);
        return NULL;
    }
    owner->wake = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    owner->tail = &owner->head;
    DvmPairedLanesConfig input = {0};
    if (owner->wake < 0 || !dvm_paired_lanes_config(&input))
    {
        dvm_paired_lanes_close(owner);
        return NULL;
    }
    owner->tags = input.tags;
    owner->tag_count = input.count;
    owner->received = inbox(input.lanes < input.count ? input.lanes : input.count);
    const StyxRpcMessageLanesConfig config = {
        .listen_address = input.local, .peer_address = input.peer, .session_key = input.key,
        .tags = input.tags, .tag_count = input.count, .queue_bytes = DVM_LANES_COPY_BYTES,
        .batch_bytes = STYXRPC_MESSAGE_PAYLOAD_MAX, .batch_records = DVM_LANES_BATCH_RECORDS,
        .reorder_window = DVM_LANES_BATCH_RECORDS, .high_records = input.base_only ? 0 : DVM_LANES_HIGH_RECORDS,
        .high_age_ms = input.base_only ? 0 : DVM_LANES_HIGH_AGE_MS,
        .high_rtt_ms = input.base_only ? 0 : DVM_LANES_HIGH_RTT_MS,
        .probe_interval_ms = DVM_LANES_PROBE_MS, .retry_ms = DVM_LANES_RETRY_MS,
        .io_buffer_bytes = STYXRPC_MESSAGE_PAYLOAD_MAX, .idle_ms = DVM_LANES_IDLE_MS,
        .recv = receive, .notify = notify, .state = owner};
    owner->lanes = styxrpc_message_lanes_create(&config);
    OPENSSL_cleanse(input.key, sizeof(input.key));
    StyxRpcMessageType types[STYXRPC_MESSAGE_LANES_TYPES + 1U];
    const StyxRpcMessageSpec spec = {.types = types, .count = sizeof(types) / sizeof(types[0])};
    if (!owner->received || !owner->lanes ||
        !styxrpc_message_lanes_size_trigger(owner->lanes, input.base_only ? 0 : DVM_LANES_HIGH_BYTES) ||
        !styxrpc_message_lanes_types(owner->lanes, types, 11, 12) ||
        !styxrpc_message_lanes_parallel(owner->lanes, input.lanes, STYXRPC_MESSAGE_PAYLOAD_MAX, 13, &types[2]) ||
        styxrpc_messages_open_at(client, DVM_PAIRED_LANES_PORT, &spec, &owner->port) != STYXRPC_OK ||
        styxrpc_messages_evented(owner->port, notify, owner) != STYXRPC_OK ||
        pthread_create(&owner->owner, NULL, run, owner))
    {
        dvm_paired_lanes_close(owner);
        return NULL;
    }
    owner->started = 1;
    return owner;
}


/* EN/RU: See paired_lanes.h. / См. paired_lanes.h. */
StyxRpcStatus dvm_paired_lanes_send(DvmPairedLanes *owner, StyxRpcExchangeKind kind,
    const void *data, size_t size)
{
    unsigned char wire[STYXRPC_MESSAGE_PAYLOAD_MAX];
    if (kind != STYXRPC_EXCHANGE_RECORD)
    {
        if (styxrpc_exchange_pack_record(kind, data, size, wire, sizeof(wire), &size) != FVM_S_OK)
        {
            return STYXRPC_INVALID;
        }
        data = wire;
    }
    uint32_t tag = route(owner, data, size);
    if (!tag || size > STYXRPC_MESSAGE_LANES_PAYLOAD_MAX)
    {
        return STYXRPC_INVALID;
    }
    if (pthread_mutex_trylock(&owner->lock))
    {
        return STYXRPC_MORE;
    }
    StyxRpcStatus result = STYXRPC_INVALID;
    if (!owner->failed && !__atomic_load_n(&owner->stopping, __ATOMIC_ACQUIRE))
    {
        if (owner->queued_records == DVM_LANES_COPY_RECORDS || size > DVM_LANES_COPY_BYTES - owner->queued_bytes)
        {
            result = STYXRPC_MORE;
        }
        else
        {
            DvmLaneRecord *record = malloc(sizeof(*record) + size);
            if (record)
            {
                *record = (DvmLaneRecord){.size = size, .tag = tag};
                memcpy(record->data, data, size);
                *owner->tail = record;
                owner->tail = &record->next;
                owner->queued_bytes += size;
                ++owner->queued_records;
                result = STYXRPC_OK;
            }
        }
    }
    pthread_mutex_unlock(&owner->lock);
    if (result == STYXRPC_OK)
    {
        notify(owner);
    }
    return result;
}


/* EN/RU: See paired_lanes.h. / См. paired_lanes.h. */
StyxRpcStatus dvm_paired_lanes_recv(DvmPairedLanes *owner, StyxRpcExchangeKind *kind,
    void *bytes, size_t capacity, size_t *size)
{
    if (pthread_mutex_trylock(&owner->lock))
    {
        return STYXRPC_MORE;
    }
    StyxRpcStatus result = styxrpc_exchange_recv(owner->received, STYXRPC_EXCHANGE_TYPED,
        kind, bytes, capacity, size);
    if (result == STYXRPC_MORE && owner->failed)
    {
        result = STYXRPC_INVALID;
    }
    pthread_mutex_unlock(&owner->lock);
    if (result == STYXRPC_OK)
    {
        notify(owner);
    }
    return result;
}


/* EN/RU: See paired_lanes.h. / См. paired_lanes.h. */
void dvm_paired_lanes_close(DvmPairedLanes *owner)
{
    if (!owner)
    {
        return;
    }
    if (owner->started)
    {
        __atomic_store_n(&owner->stopping, 1, __ATOMIC_RELEASE);
        notify(owner);
        pthread_join(owner->owner, NULL);
    }
    else
    {
        styxrpc_messages_close(owner->port);
    }
    styxrpc_message_lanes_close(owner->lanes);
    styxrpc_exchange_destroy(owner->received);
    while (owner->head)
    {
        pop(owner);
    }
    if (owner->wake >= 0)
    {
        close(owner->wake);
    }
    free(owner->tags);
    pthread_mutex_destroy(&owner->lock);
    free(owner);
}
