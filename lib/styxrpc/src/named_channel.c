/* Copyright (c) 2026 bhgv
 * EN: Own named ports and transfer leased frames between fids and their FIFO.
 * RU: Владеть портами и передавать арендованные кадры между fid и буфером.
 */
#include "named_cell_store.h"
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


/* EN: Port wire admission choices; capacities and profiles are immutable.
 * RU: Варианты обрамления порта; профиль и ёмкость фиксируются при открытии. */
enum NamedProfile
{
    NAMED_PROFILE_OLD = 0,    /* Original tagged frames. */
    NAMED_PROFILE_RECORD = 1, /* Unified framing with original typed bodies. */
    NAMED_PROFILE_NESTED = 2  /* Unified typed containers with complete children. */
};


typedef struct NamedChannel
{
    struct NamedChannel *next;        /* Next live name in the same registry. */
    StyxRpcNamedEndpoint *head;       /* Oldest unresolved operation. */
    StyxRpcNamedEndpoint *tail;       /* Newest unresolved operation. */
    uint64_t lease;                  /* Exact native name reservation. */
    unsigned participants;           /* Every enrolled endpoint owns one reference. */
    unsigned srecord;                /* Zero or the negotiated S-record profile. */
    unsigned slots;                  /* Immutable FIFO capacity. Zero selects rendezvous. */
    unsigned first;                  /* Index of oldest queued frame under registry lock. */
    unsigned count;                  /* Queued frames under registry lock. */
    char path[STYXRPC_VFS_PATH_MAX];   /* Absolute NUL-terminated name. */
    NamedFrame queue[];              /* Ring that owns accepted frames until recv or final close. */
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
    NamedCells cells;      /* Live leases and transfer pins under lock. */
    StyxRpcCellEntropy entropy; /* Issuer callback for unpredictable cell capabilities. */
    void *entropy_state;   /* Borrowed by entropy for the lifetime of the registry. */
    StyxRpcNamedClaim claim; /* Reserves a new name in the ordinary namespace. */
    StyxRpcNamedVisible visible; /* Verifies the exact claim before another participant joins. */
    StyxRpcNamedDrop drop;   /* Removes the claim from the ordinary namespace. */
    void *state;             /* Borrowed by claim/drop until destroy. */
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
    size_t delivered;                /* Confirmed bytes in the current reply. */
    unsigned pending;                /* Read/write opcode while in the FIFO. */
    int ready;                       /* Reply available for transfer. */
    int failed;                      /* Terminal protocol error on this endpoint. */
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


#include "named_channel_queue.inc"
#include "named_carrier_ticket.inc"


/* EN/RU: See named_channel.h. / См. named_channel.h. */
void styxrpc_named_retire(StyxRpcNamedEndpoint *endpoint)
{
    if (!endpoint)
    {
        return;
    }
    StyxRpcNamedRegistry *registry = endpoint->registry;
    NamedChannel *channel = endpoint->channel;
    pthread_mutex_lock(&registry->lock);
    if (endpoint->pending)
    {
        unlink_waiter(channel, endpoint);
    }
    abandon_ticket(endpoint);
    styxrpc_cells_release(&registry->cells, endpoint->cell);
    release_frame(&registry->cells, &endpoint->frame);
    pthread_mutex_unlock(&registry->lock);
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
            for (unsigned i = 0; i < channel->slots; ++i)
            {
                release_frame(&registry->cells, &channel->queue[i]);
            }
            pthread_mutex_unlock(&registry->lock);
            if (registry->drop)
            {
                registry->drop(registry->state, channel->path, channel->lease);
            }
            free(channel);
        }
        pthread_mutex_unlock(&registry->names_lock);
    }
    free(endpoint);
}


/* EN: Join or create the name once VFS admission has succeeded.
 * RU: Присоединить участника или создать имя после проверки VFS. */
static int enroll(StyxRpcNamedEndpoint *endpoint)
{
    char path[STYXRPC_VFS_PATH_MAX];
    const unsigned operation = endpoint->header[0];
    const int buffered = operation != STYXRPC_NAMED_OPEN;
    const unsigned requested = buffered ? endpoint->frame.body[0] : 0;
    const unsigned srecord = operation != STYXRPC_NAMED_OPEN_SRECORD ? NAMED_PROFILE_OLD :
        (requested & STYXRPC_SRECORD_NESTED_SLOTS) ? NAMED_PROFILE_NESTED : NAMED_PROFILE_RECORD;
    const unsigned slots = srecord ? requested & ~STYXRPC_SRECORD_NESTED_SLOTS : requested;
    const size_t length = endpoint->frame.length - buffered;
    const unsigned char *name = endpoint->frame.body + buffered;
    if (endpoint->channel || !length || length >= sizeof(path) ||
        (buffered && ((!srecord && !slots) || slots > STYXRPC_NAMED_SLOTS)) || memchr(name, 0, length))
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
    if (channel && (channel->slots != slots || channel->srecord != srecord ||
        (registry->visible && !registry->visible(registry->state, path, channel->lease))))
    {
        pthread_mutex_unlock(&registry->names_lock);
        return 0;
    }
    if (!channel)
    {
        channel = calloc(1, sizeof(*channel) + slots * sizeof(channel->queue[0]));
        if (channel)
        {
            channel->lease = registry->claim ? registry->claim(registry->state, path) : 1;
            if (channel->lease)
            {
                channel->slots = slots;
                channel->srecord = srecord;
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


/* EN: Check the requested operation and length against the bound fid role.
 * RU: Проверить операцию и длину с учётом роли открытого fid. */
static int valid_body(const StyxRpcNamedEndpoint *endpoint, unsigned operation, size_t length)
{
    if (endpoint->channel)
    {
        return (operation == STYXRPC_NAMED_READ && !length) ||
            (operation == STYXRPC_NAMED_WRITE && length && length <= STYXRPC_NAMED_MAX);
    }
    if (endpoint->cell)
    {
        return ((operation == STYXRPC_CELL_GET || operation == STYXRPC_CELL_SAMPLE) && !length) ||
            (operation == STYXRPC_CELL_SET && length && length <= STYXRPC_NAMED_MAX) ||
            (operation == STYXRPC_CELL_COMMIT && length > STYXRPC_CELL_REVISION && length <= STYXRPC_CELL_VERSIONED_MAX);
    }
    return (operation == STYXRPC_CARRIER_RESERVE && length && length <= STYXRPC_NAMED_CARRIER_MAX) ||
        ((operation == STYXRPC_CARRIER_TAKE || operation == STYXRPC_CARRIER_DROP) &&
            length == STYXRPC_CARRIER_TICKET) ||
        (operation == STYXRPC_NAMED_OPEN && length && length < STYXRPC_VFS_PATH_MAX) ||
        ((operation == STYXRPC_NAMED_OPEN_BUFFERED || operation == STYXRPC_NAMED_OPEN_SRECORD) &&
            length > 1 && length <= STYXRPC_VFS_PATH_MAX) ||
        (operation == STYXRPC_CELL_NEW && length && length <= STYXRPC_NAMED_MAX) ||
        (operation == STYXRPC_CELL_ATTACH && length == STYXRPC_CELL_TOKEN);
}


/* EN: Decode a complete request header and allocate the exact sized staging buffer.
 * RU: Разобрать полный заголовок и выделить буфер точной длины. */
static int begin_body(StyxRpcNamedEndpoint *endpoint)
{
    const unsigned char *header = endpoint->header;
    unsigned operation = header[0];
    size_t length = ((uint32_t)header[1] << 24) | ((uint32_t)header[2] << 16) |
        ((uint32_t)header[3] << 8) | header[4];
    if (!valid_body(endpoint, operation, length))
    {
        return 0;
    }
    endpoint->frame.length = length;
    endpoint->frame.body = length ? malloc(length) : NULL;
    return !length || endpoint->frame.body != NULL;
}


/* EN/RU: See named_channel.h. / См. named_channel.h. */
int styxrpc_named_submit(StyxRpcNamedEndpoint *endpoint, uint64_t offset, const void *data, size_t size)
{
    /* Endpoint I/O is serialized by its fid. Only pairing can touch a pending endpoint. */
    pthread_mutex_lock(&endpoint->registry->lock);
    int idle = !endpoint->pending && !endpoint->ready && !endpoint->failed;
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
    if (size > endpoint->frame.length - filled)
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
        if (endpoint->header[0] == STYXRPC_NAMED_OPEN || endpoint->header[0] == STYXRPC_NAMED_OPEN_BUFFERED ||
            endpoint->header[0] == STYXRPC_NAMED_OPEN_SRECORD)
        {
            endpoint->failed = !enroll(endpoint);
            return !endpoint->failed;
        }
        if (endpoint->header[0] >= STYXRPC_CARRIER_RESERVE && endpoint->header[0] <= STYXRPC_CARRIER_DROP)
        {
            endpoint->failed = !ticket_request(endpoint);
            return !endpoint->failed;
        }
        endpoint->failed = endpoint->channel ? !pair_or_wait(endpoint, endpoint->header[0]) :
            !cell_request(endpoint);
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
