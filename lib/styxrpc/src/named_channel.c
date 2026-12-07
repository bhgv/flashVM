/* Copyright (c) 2026 bhgv
 * EN: Own named ports and transfer leased frames between fids and their FIFO.
 * RU: Владеть портами и передавать арендованные кадры между fid и буфером.
 */
#include "named_cell_store.h"
#include "named_wait.h"
#include "styxrpc/diagnostics.h"
#include "styxrpc/named_srecord.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>



/* EN: Single owner for a message buffer and the cells it keeps reachable.
 * RU: Единый владелец буфера сообщения и удерживаемых им ячеек. */
typedef struct NamedFrame
{
    unsigned char *body; /* Owned frame or reply payload. */
    size_t length;       /* Exact extent of the owned payload. */
    NamedCellPins pins;   /* Owned live cells referenced by that frame. */
} NamedFrame;


typedef struct NamedChannel
{
    struct NamedChannel *next;        /* Next live name in the same registry. */
    StyxRpcNamedEndpoint *head;       /* Oldest unresolved operation. */
    StyxRpcNamedEndpoint *tail;       /* Newest unresolved operation. */
    uint64_t lease;                  /* Exact native name reservation. */
    unsigned participants;           /* Every enrolled endpoint owns one reference. */
    uint32_t slots;                  /* FIFO limit. Zero means rendezvous by name, unbounded by token. */
    unsigned allocated;              /* Current ring allocation. */
    unsigned first;                  /* Index of oldest queued frame under registry lock. */
    unsigned count;                  /* Queued frames under registry lock. */
    char path[STYXRPC_VFS_PATH_MAX];   /* Absolute NUL-terminated name. */
    unsigned char token[STYXRPC_CHANNEL_TOKEN]; /* Opaque grant; valid when path is empty. */
    NamedFrame *queue;               /* Ring that owns accepted frames until recv or final close. */
} NamedChannel;

/* EN: One channel-carried token and the exact frame it owns until redemption.
 * RU: Один передаваемый жетон и его точный кадр до погашения. */
typedef struct NamedCarrierTicket
{
    struct NamedCarrierTicket *next; /* Pending issuer entries. */
    NamedFrame frame;                 /* Owned record bytes and pins. */
    int published;                     /* Complete token reply has been emitted. */
    unsigned char token[STYXRPC_CARRIER_TICKET]; /* Unpredictable issuer-local identity. */
} NamedCarrierTicket;


struct StyxRpcNamedRegistry
{
    pthread_mutex_t lock;      /* Serializes pending request/reply state. */
    pthread_mutex_t names_lock; /* Serializes admission and last close; acquire before lock if both are needed. */
    NamedChannel *names;   /* Owned live names. */
    NamedCarrierTicket *tickets; /* Outstanding carrier handoffs under lock. */
    size_t pending_tickets;       /* Bounded number of held transfers. */
    uint64_t ticket_serial;       /* Never reused during this registry's lifetime. */
    uint64_t channel_serial;      /* Never reused for a private channel grant. */
    NamedCells cells;      /* Live leases and transfer pins under lock. */
    StyxRpcCellEntropy entropy; /* Issuer callback for unpredictable cell capabilities. */
    void *entropy_state;   /* Borrowed by entropy for the lifetime of the registry. */
    StyxRpcNamedClaim claim; /* Reserves a new name in the ordinary namespace. */
    StyxRpcNamedVisible visible; /* Verifies the exact claim before another participant joins. */
    StyxRpcNamedDrop drop;   /* Removes the claim from the ordinary namespace. */
    void *state;             /* Borrowed by claim/drop until destroy. */
    int diagnostics_enabled; /* Set once before the registry starts. */
    StyxRpcNamedDiagnostics diagnostics; /* Cumulative counters under the operation lock. */
};

struct StyxRpcNamedEndpoint
{
    StyxRpcNamedRegistry *registry;  /* Borrowed from the native provider. */
    NamedChannel *channel;           /* One owned enrollment, NULL until open. */
    NamedCell *cell;                 /* Cell lease on a cell operation fid. */
    StyxRpcNamedEndpoint *next;      /* Pending FIFO only. */
    NamedFrame frame;                /* Request or reply and its exact transfer pins. */
    NamedCarrierTicket *unpublished;  /* Reserved ticket until its reply completes. */
    unsigned char header[STYXRPC_NAMED_HEADER]; /* Partial request header. */
    size_t staged;                   /* Confirmed bytes in the current request. */
    size_t staging_capacity;         /* Allocated body bytes for the current request only. */
    size_t delivered;                /* Confirmed bytes in the current reply. */
    unsigned pending;                /* Read/write opcode while in the FIFO. */
    int held_record;                 /* Dedicated record lease until this fid retires. */
    int ready;                       /* Reply available for transfer. */
    int failed;                      /* Terminal protocol error on this endpoint. */
    int closed;                      /* Enrollment retired by a confirmed explicit leave. */
    uint64_t wait_since;             /* Monotonic start of a pending operation, if measured. */
    void (*wake)(void *);            /* Optional native readiness signal under the registry lock. */
    void *wake_state;                /* Borrowed by wake until the fid owner detaches it. */
};


/* EN/RU: See named_channel.h. / См. named_channel.h. */
StyxRpcNamedRegistry *styxrpc_named_registry(StyxRpcNamedClaim claim,
    StyxRpcNamedVisible visible, StyxRpcNamedDrop drop, void *state)
{
    if ((claim != NULL) != (drop != NULL))
    {
        return NULL;
    }
    StyxRpcNamedRegistry *registry = calloc(1, sizeof(*registry));
    if (registry && pthread_mutex_init(&registry->lock, NULL))
    {
        free(registry);
        registry = NULL;
    }
    if (registry && pthread_mutex_init(&registry->names_lock, NULL))
    {
        pthread_mutex_destroy(&registry->lock);
        free(registry);
        registry = NULL;
    }
    if (registry)
    {
        registry->claim = claim;
        registry->visible = visible;
        registry->drop = drop;
        registry->state = state;
    }
    return registry;
}


/* EN/RU: See named_cell.h. / См. named_cell.h. */
int styxrpc_named_cells_enable(StyxRpcNamedRegistry *registry, StyxRpcCellEntropy entropy, void *state)
{
    if (!registry || !entropy || registry->entropy)
    {
        return 0;
    }
    registry->entropy = entropy;
    registry->entropy_state = state;
    return 1;
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
void styxrpc_named_destroy(StyxRpcNamedRegistry *registry)
{
    if (registry)
    {
        while (registry->tickets)
        {
            NamedCarrierTicket *ticket = registry->tickets;
            registry->tickets = ticket->next;
            styxrpc_cells_unpin(&registry->cells, &ticket->frame.pins);
            free(ticket->frame.body);
            free(ticket);
        }
        pthread_mutex_destroy(&registry->names_lock);
        pthread_mutex_destroy(&registry->lock);
        free(registry);
    }
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
StyxRpcNamedEndpoint *styxrpc_named_endpoint(StyxRpcNamedRegistry *registry)
{
    StyxRpcNamedEndpoint *endpoint = registry ? calloc(1, sizeof(*endpoint)) : NULL;
    if (endpoint)
    {
        endpoint->registry = registry;
    }
    return endpoint;
}


#include "named_diagnostics.inc"
#include "named_channel_queue.inc"
#include "named_carrier_ticket.inc"
#include "named_report.inc"


/* EN/RU: See named_wait.h. / См. named_wait.h. */
void styxrpc_named_listen(StyxRpcNamedEndpoint *endpoint, void (*wake)(void *), void *state)
{
    pthread_mutex_lock(&endpoint->registry->lock);
    endpoint->wake = wake;
    endpoint->wake_state = state;
    if (endpoint->ready)
    {
        wake(state);
    }
    pthread_mutex_unlock(&endpoint->registry->lock);
}


/* EN/RU: See named_wait.h. / См. named_wait.h. */
void styxrpc_named_unlisten(StyxRpcNamedEndpoint *endpoint, int cancel)
{
    StyxRpcNamedRegistry *registry = endpoint->registry;
    pthread_mutex_lock(&registry->lock);
    endpoint->wake = NULL;
    endpoint->wake_state = NULL;
    if (cancel && endpoint->pending)
    {
        abandon_waiter(endpoint);
        endpoint->failed = 1;
        release_frame(&registry->cells, &endpoint->frame);
    }
    pthread_mutex_unlock(&registry->lock);
}


/* EN: Drop an idle endpoint's membership. Retire the last member's queue and name.
 * RU: Снять участие свободного endpoint. Освободить очередь и имя последнего участника. */
static void retire_enrollment(StyxRpcNamedEndpoint *endpoint)
{
    StyxRpcNamedRegistry *registry = endpoint->registry;
    NamedChannel *channel = endpoint->channel;
    endpoint->channel = NULL;
    if (channel)
    {
        pthread_mutex_lock(&registry->names_lock);
        if (!--channel->participants)
        {
            NamedChannel **link = &registry->names;
            while (*link != channel)
            {
                link = &(*link)->next;
            }
            *link = channel->next;
            pthread_mutex_lock(&registry->lock);
            for (unsigned i = 0; i < channel->count; ++i)
            {
                size_t index = ((uint64_t)channel->first + i) % channel->allocated;
                release_frame(&registry->cells, &channel->queue[index]);
            }
            pthread_mutex_unlock(&registry->lock);
            if (registry->drop && channel->lease)
            {
                registry->drop(registry->state, channel->path, channel->lease);
            }
            free(channel->queue);
            free(channel);
        }
        pthread_mutex_unlock(&registry->names_lock);
    }
}


/* EN: Retire an idle private membership without waiting for garbage collection.
 * The final file write confirms retirement. Further requests on that fid fail.
 * RU: Снять свободное частное участие сразу. Запись файла подтверждает снятие.
 * Следующие запросы на этом fid отклоняются. */
static int leave(StyxRpcNamedEndpoint *endpoint)
{
    pthread_mutex_lock(&endpoint->registry->lock);
    release_frame(&endpoint->registry->cells, &endpoint->frame);
    endpoint->closed = 1;
    pthread_mutex_unlock(&endpoint->registry->lock);
    retire_enrollment(endpoint);
    return 1;
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
void styxrpc_named_retire(StyxRpcNamedEndpoint *endpoint)
{
    if (!endpoint)
    {
        return;
    }
    StyxRpcNamedRegistry *registry = endpoint->registry;
    pthread_mutex_lock(&registry->lock);
    if (endpoint->pending)
    {
        abandon_waiter(endpoint);
    }
    abandon_ticket(endpoint);
    styxrpc_cells_release(&registry->cells, endpoint->cell);
    release_frame(&registry->cells, &endpoint->frame);
    pthread_mutex_unlock(&registry->lock);
    retire_enrollment(endpoint);
    free(endpoint);
}


/* EN: Join or create the name once VFS admission has succeeded.
 * RU: Присоединить участника или создать имя после проверки VFS. */
static int enroll(StyxRpcNamedEndpoint *endpoint)
{
    char path[STYXRPC_VFS_PATH_MAX];
    const unsigned slots = endpoint->frame.body[0];
    const size_t length = endpoint->frame.length - 1U;
    const unsigned char *name = endpoint->frame.body + 1;
    if (endpoint->channel || !length || length >= sizeof(path) || slots > STYXRPC_NAMED_SLOTS ||
        memchr(name, 0, length))
    {
        return 0;
    }
    memcpy(path, name, length);
    path[length] = 0;
    StyxRpcNamedRegistry *registry = endpoint->registry;
    if (!styxrpc_named_path(path))
    {
        return 0;
    }
    pthread_mutex_lock(&registry->names_lock);
    NamedChannel *channel = registry->names;
    while (channel && strcmp(channel->path, path))
    {
        channel = channel->next;
    }
    if (channel && (channel->slots != slots ||
        (registry->visible && !registry->visible(registry->state, path, channel->lease))))
    {
        pthread_mutex_unlock(&registry->names_lock);
        return 0;
    }
    if (!channel)
    {
        channel = calloc(1, sizeof(*channel));
        if (channel)
        {
            channel->lease = registry->claim ? registry->claim(registry->state, path) : 1;
            if (channel->lease)
            {
                channel->slots = slots;
                strcpy(channel->path, path);
                channel->next = registry->names;
                registry->names = channel;
            }
            else
            {
                free(channel);
                channel = NULL;
            }
        }
    }
    if (channel)
    {
        ++channel->participants;
        endpoint->channel = channel;
    }
    pthread_mutex_unlock(&registry->names_lock);
    free(endpoint->frame.body);
    endpoint->frame.body = NULL;
    endpoint->frame.length = 0;
    return channel != NULL;
}

#include "named_channel_private.inc"

/* EN: Apply one complete cell command under the registry's operation lock.
 * RU: Выполнить полную команду ячейки под блокировкой операций реестра. */
static int cell_request(StyxRpcNamedEndpoint *endpoint)
{
    NamedCells *cells = &endpoint->registry->cells;
    unsigned char *reply = NULL;
    size_t reply_size = 0;
    int accepted = 0;
    pthread_mutex_lock(&endpoint->registry->lock);
    switch (endpoint->header[0])
    {
    case STYXRPC_CELL_NEW:
        if (styxrpc_cell_value(endpoint->frame.body, endpoint->frame.length))
        {
            unsigned char nonce[STYXRPC_CELL_NONCE];
            StyxRpcNamedRegistry *registry = endpoint->registry;
            if (registry->entropy && registry->entropy(registry->entropy_state, nonce, sizeof(nonce)))
            {
                reply = malloc(STYXRPC_CELL_TOKEN);
                if (reply)
                {
                    endpoint->cell = styxrpc_cells_create(cells, nonce, endpoint->frame.body, endpoint->frame.length, reply);
                    reply_size = STYXRPC_CELL_TOKEN;
                    accepted = endpoint->cell != NULL;
                }
            }
        }
        break;
    case STYXRPC_CELL_ATTACH:
        endpoint->cell = styxrpc_cells_attach(cells, endpoint->frame.body);
        accepted = endpoint->cell != NULL;
        break;
    default:
        accepted = styxrpc_cells_execute(endpoint->cell, endpoint->header[0],
            &endpoint->frame.body, endpoint->frame.length, &reply, &reply_size);
        break;
    }
    free(endpoint->frame.body);
    if (!accepted)
    {
        free(reply);
        reply = NULL;
        reply_size = 0;
    }
    endpoint->frame.body = reply;
    endpoint->frame.length = reply_size;
    endpoint->ready = reply != NULL;
    pthread_mutex_unlock(&endpoint->registry->lock);
    return accepted;
}


#include "named_channel_request.inc"


/* EN/RU: See named_channel.h. / См. named_channel.h. */
int styxrpc_named_submit(StyxRpcNamedEndpoint *endpoint, uint64_t offset, const void *data, size_t size)
{
    /* Endpoint I/O is serialized by its fid. Only pairing can touch a pending endpoint. */
    pthread_mutex_lock(&endpoint->registry->lock);
    int idle = !endpoint->pending && !endpoint->ready && !endpoint->failed && !endpoint->closed;
    pthread_mutex_unlock(&endpoint->registry->lock);
    if (!idle || !data || !size || offset != endpoint->staged)
    {
        return 0;
    }
    const unsigned char *bytes = data;
    size_t prefix = endpoint->staged < STYXRPC_NAMED_HEADER ? STYXRPC_NAMED_HEADER - endpoint->staged : 0;
    if (prefix)
    {
        size_t copied = prefix < size ? prefix : size;
        memcpy(endpoint->header + endpoint->staged, bytes, copied);
        endpoint->staged += copied;
        size -= copied;
        bytes += copied;
        if (endpoint->staged < STYXRPC_NAMED_HEADER)
        {
            return 1;
        }
        if (!begin_body(endpoint))
        {
            endpoint->failed = 1;
            return 0;
        }
    }
    size_t filled = endpoint->staged - STYXRPC_NAMED_HEADER;
    if (size > endpoint->frame.length - filled || !reserve_body(endpoint, filled + size))
    {
        endpoint->failed = 1;
        return 0;
    }
    if (size)
    {
        memcpy(endpoint->frame.body + filled, bytes, size);
        endpoint->staged += size;
    }
    if (filled + size == endpoint->frame.length)
    {
        endpoint->staged = 0;
        const unsigned operation = endpoint->header[0];
        int accepted;
        if (operation != STYXRPC_NAMED_STATS)
        {
            diagnostic_request(endpoint->registry, 0);
        }
        if (operation == STYXRPC_NAMED_OPEN_SRECORD)
        {
            accepted = enroll(endpoint);
        }
        else if (operation == STYXRPC_CHANNEL_NEW || operation == STYXRPC_CHANNEL_JOIN)
        {
            accepted = enroll_private(endpoint, operation);
        }
        else if (operation == STYXRPC_CHANNEL_STATE || operation == STYXRPC_CHANNEL_CAPACITY)
        {
            accepted = private_control(endpoint, operation);
        }
        else if (operation == STYXRPC_CHANNEL_LEAVE)
        {
            accepted = leave(endpoint);
        }
        else if (operation >= STYXRPC_CARRIER_RESERVE && operation <= STYXRPC_CARRIER_DROP)
        {
            accepted = ticket_request(endpoint);
        }
        else if (operation == STYXRPC_NAMED_HOLD_RECORD)
        {
            accepted = hold_record(endpoint);
        }
        else if (operation == STYXRPC_NAMED_STATS)
        {
            accepted = report_registry(endpoint);
        }
        else
        {
            accepted = endpoint->channel ? pair_or_wait(endpoint, operation) : cell_request(endpoint);
        }
        if (!accepted && operation != STYXRPC_NAMED_STATS)
        {
            diagnostic_request(endpoint->registry, 1);
        }
        endpoint->failed = !accepted;
        return !endpoint->failed;
    }
    return 1;
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
int styxrpc_named_reply(StyxRpcNamedEndpoint *endpoint, uint64_t offset, void *data, size_t capacity, size_t *used)
{
    StyxRpcNamedRegistry *registry = endpoint->registry;
    unsigned char *bytes = data;
    pthread_mutex_lock(&registry->lock);
    int valid = !endpoint->failed && offset == endpoint->delivered && (endpoint->pending || endpoint->ready);
    *used = 0;
    if (valid && endpoint->ready)
    {
        size_t end = STYXRPC_NAMED_REPLY + endpoint->frame.length;
        size_t next = endpoint->delivered;
        while (next < STYXRPC_NAMED_REPLY && capacity)
        {
            *bytes++ = (unsigned char)(endpoint->frame.length >> (8U * (STYXRPC_NAMED_REPLY - next - 1)));
            ++next;
            --capacity;
        }
        size_t remaining = end - next;
        size_t chunk = remaining < capacity ? remaining : capacity;
        if (chunk)
        {
            memcpy(bytes, endpoint->frame.body + next - STYXRPC_NAMED_REPLY, chunk);
            next += chunk;
        }
        *used = next - endpoint->delivered;
        endpoint->delivered = next;
        if (next == end)
        {
            publish_ticket(endpoint);
            free(endpoint->frame.body);
            endpoint->frame.body = NULL;
            endpoint->ready = 0;
            endpoint->delivered = 0;
            endpoint->frame.length = 0;
        }
    }
    pthread_mutex_unlock(&registry->lock);
    return valid;
}
