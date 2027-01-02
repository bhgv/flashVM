/* Copyright (c) 2026 bhgv
 * EN: Queue application records, select extra-lane batches and dispatch ordered messages.
 * RU: Ставить записи в очередь, выделять пакеты для отдельного канала и доставлять их по порядку.
 */
#include "message_lanes_internal.h"
#include <arpa/inet.h>
#include <limits.h>
#include <openssl/crypto.h>
#include <stdlib.h>
#include <string.h>


/* EN: Validate a numeric IP literal, without DNS or allocating a socket.
 * RU: Проверить числовой IP без DNS и выделения сокета. */
static int address_ok(const char *text)
{
    struct in6_addr ip6;
    struct in_addr ip4;
    return text && (inet_pton(AF_INET, text, &ip4) == 1 || inet_pton(AF_INET6, text, &ip6) == 1);
}


/* EN: Check sizes, distinct tags and required settings before copying config.
 * RU: Проверить размеры, уникальность тегов и обязательные настройки. */
static int valid(const StyxRpcMessageLanesConfig *config)
{
    if (!config || !config->tags || !config->tag_count || config->side > 1 || !config->session_key ||
        !config->queue_bytes || !config->batch_bytes || config->batch_bytes > config->queue_bytes ||
        !config->batch_records || !config->reorder_window || !config->io_buffer_bytes ||
        config->tag_count > SIZE_MAX / sizeof(LaneTag) || config->idle_ms <= 0 ||
        (config->high_rtt_ms && !config->probe_interval_ms) ||
        !config->recv || !address_ok(config->listen_address) ||
        !address_ok(config->peer_address))
    {
        return 0;
    }
    for (size_t i = 0; i < config->tag_count; ++i)
    {
        if (!config->tags[i])
        {
            return 0;
        }
        for (size_t j = 0; j < i; ++j)
        {
            if (config->tags[i] == config->tags[j])
            {
                return 0;
            }
        }
    }
    return 1;
}


/* EN/RU: See message_lanes.h. / См. message_lanes.h. */
StyxRpcMessageLanes *styxrpc_message_lanes_create(const StyxRpcMessageLanesConfig *config)
{
    if (!valid(config))
    {
        return NULL;
    }
    StyxRpcMessageLanes *lanes = calloc(1, sizeof(*lanes));
    if (!lanes)
    {
        return NULL;
    }
    lanes->tags = calloc(config->tag_count, sizeof(*lanes->tags));
    lanes->tx = calloc(1, sizeof(*lanes->tx));
    lanes->rx = calloc(1, sizeof(*lanes->rx));
    lanes->order = styxordercreate(LANE_RECORD_LIMIT, config->reorder_window);
    if (!lanes->tags || !lanes->tx || !lanes->rx || !lanes->order)
    {
        styxrpc_message_lanes_close(lanes);
        return NULL;
    }
    lanes->config = *config;
    lanes->config.tags = NULL;
    lanes->config.session_key = NULL;
    lanes->config.listen_address = NULL;
    lanes->config.peer_address = NULL;
    lanes->outbound_id = config->side ? 1 : 0;
    lanes->capacity = 1;
    lanes->send_limit = 1;
    lanes->receive_limit = config->batch_bytes;
    for (size_t i = 0; i < config->tag_count; ++i)
    {
        lanes->tags[i].id = config->tags[i];
        lanes->tags[i].tail = &lanes->tags[i].head;
    }
    memcpy(lanes->key, config->session_key, sizeof(lanes->key));
    strcpy(lanes->listen_address, config->listen_address);
    strcpy(lanes->peer_address, config->peer_address);
    return lanes;
}


/* EN/RU: See message_lanes.h. / См. message_lanes.h. */
int styxrpc_message_lanes_types(StyxRpcMessageLanes *lanes,
    StyxRpcMessageType types[STYXRPC_MESSAGE_LANES_TYPES], uint32_t lane_tag, uint32_t tcp_tag)
{
    if (!lanes || !types || !lane_tag || !tcp_tag || lane_tag == tcp_tag)
    {
        return 0;
    }
    types[0] = (StyxRpcMessageType){STYXRPC_MESSAGE_LANES_TYPE, STYXRPC_MESSAGE_LANES_VERSION,
        lane_tag, styxrpc_lanes_recv, lanes};
    types[1] = (StyxRpcMessageType){STYXRPC_BULK_TCP_TYPE, STYXRPC_BULK_TCP_VERSION,
        tcp_tag, styxrpc_lanes_tcp_recv, lanes};
    return 1;
}


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
LaneTag *styxrpc_lanes_tag(const StyxRpcMessageLanes *lanes, uint32_t tag)
{
    size_t i = 0;
    while (i < lanes->config.tag_count && lanes->tags[i].id != tag)
    {
        ++i;
    }
    return i < lanes->config.tag_count ? &lanes->tags[i] : NULL;
}


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
LaneEpoch *styxrpc_lanes_epoch(LaneEpoch *slots, size_t count, uint64_t id)
{
    for (size_t i = 0; i < count; ++i)
    {
        if (slots[i].id == id)
        {
            return &slots[i];
        }
    }
    return NULL;
}


/* EN/RU: See message_lanes.h. / См. message_lanes.h. */
int styxrpc_message_lanes_size_trigger(StyxRpcMessageLanes *lanes, size_t high_bytes)
{
    if (!lanes || lanes->port || high_bytes > lanes->config.batch_bytes)
    {
        return 0;
    }
    lanes->high_bytes = high_bytes;
    return 1;
}


/* EN/RU: See message_lanes.h. / См. message_lanes.h. */
StyxRpcStatus styxrpc_message_lanes_send(StyxRpcMessageLanes *lanes, uint32_t tag,
    const void *bytes, size_t size, uint64_t now_ms)
{
    if (!lanes || lanes->failed || (!bytes && size) || size > LANE_BODY_MAX)
    {
        return STYXRPC_INVALID;
    }
    LaneTag *pending = styxrpc_lanes_tag(lanes, tag);
    if (!pending || pending->ordinal == UINT64_MAX)
    {
        return STYXRPC_INVALID;
    }
    uint64_t ordinal = pending->ordinal;
    FVM_SOrdinal limbs = {(unsigned long)(ordinal >> 32), (unsigned long)(ordinal & UINT32_MAX)};
    unsigned char frame[LANE_PACKET_MAX];
    size_t used;
    if (fvm_sordered_write(&limbs, tag, bytes, size, frame, sizeof(frame), &used) != FVM_S_OK ||
        used > lanes->config.queue_bytes)
    {
        return STYXRPC_INVALID;
    }
    if (used > lanes->config.queue_bytes - lanes->queued_bytes)
    {
        return STYXRPC_MORE;
    }
    if (used > SIZE_MAX - sizeof(LanePacket))
    {
        return STYXRPC_INVALID;
    }
    LanePacket *packet = malloc(sizeof(*packet) + used);
    if (!packet)
    {
        return STYXRPC_INVALID;
    }
    *packet = (LanePacket){.queued_ms = now_ms, .ordinal = ordinal, .size = used};
    memcpy(packet->bytes, frame, used);
    *pending->tail = packet;
    pending->tail = &packet->next;
    lanes->queued_bytes += used;
    ++lanes->queued_records;
    ++pending->ordinal;
    return STYXRPC_OK;
}


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
StyxRpcStatus styxrpc_lanes_base(StyxRpcMessageLanes *lanes, const LanePacket *packet)
{
    unsigned char body[STYXRPC_MESSAGE_PAYLOAD_MAX];
    body[0] = LANE_DATA;
    memcpy(body + 1, packet->bytes, packet->size);
    return styxrpc_message_send(lanes->port, STYXRPC_MESSAGE_LANES_TYPE, STYXRPC_MESSAGE_LANES_VERSION,
        body, packet->size + 1);
}


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
int styxrpc_lanes_deliver(StyxRpcMessageLanes *lanes, const void *bytes, size_t size)
{
    FVM_SOrderedRecord frame;
    size_t used;
    if (fvm_sordered_read(bytes, size, LANE_RECORD_LIMIT, &frame, &used) != FVM_S_OK ||
        used != size || frame.record.size > LANE_BODY_MAX ||
        !styxrpc_lanes_tag(lanes, (uint32_t)frame.record.tag))
    {
        return 0;
    }
    return styxrpc_lanes_order(lanes, (uint32_t)frame.record.tag, bytes, size);
}


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
int styxrpc_lanes_order(StyxRpcMessageLanes *lanes, uint32_t tag, const void *bytes, size_t size)
{
    int accepted = styxorderfeed(lanes->order, bytes, size);
    if (accepted == STYX_ORDER_DUPLICATE)
    {
        return 1;
    }
    if (accepted != STYX_ORDER_ACCEPTED)
    {
        return 0;
    }
    unsigned char body[LANE_BODY_MAX];
    unsigned long long ordinal;
    size_t used;
    int result;
    while ((result = styxordernext(lanes->order, tag, &ordinal, body, sizeof(body),
        &used)) == STYX_ORDER_RECORD)
    {
        if (!lanes->config.recv(lanes->config.state, tag, (uint64_t)ordinal, body, used))
        {
            return 0;
        }
    }
    return result == STYX_ORDER_EMPTY;
}


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
void styxrpc_lanes_discard(StyxRpcMessageLanes *lanes, LanePacket *packet)
{
    while (packet)
    {
        LanePacket *next = packet->next;
        lanes->queued_bytes -= packet->size;
        free(packet);
        packet = next;
    }
}


/* EN/RU: See message_lanes.h. / См. message_lanes.h. */
StyxRpcStatus styxrpc_message_lanes_step(StyxRpcMessageLanes *lanes, StyxRpcMessagePort *port,
    uint64_t now_ms)
{
    if (!lanes || !port || lanes->failed || (lanes->port && lanes->port != port))
    {
        return STYXRPC_INVALID;
    }
    lanes->port = port;
    StyxRpcStatus control = styxrpc_lanes_control(lanes, now_ms);
    StyxRpcStatus scheduled = control == STYXRPC_INVALID ? control : styxrpc_lanes_schedule(lanes, now_ms);
    if (scheduled == STYXRPC_INVALID)
    {
        lanes->failed = 1;
        return STYXRPC_INVALID;
    }
    return control == STYXRPC_OK || scheduled == STYXRPC_OK ? STYXRPC_OK : STYXRPC_MORE;
}


/* EN: Keep the earliest future timeout; an expired action was tried by step.
 * RU: Сохранить ближайший будущий срок; истёкший уже обработан в step. */
static void future_delay(int *delay, uint64_t now, uint64_t at, uint64_t interval)
{
    uint64_t end = at > UINT64_MAX - interval ? UINT64_MAX : at + interval;
    if (end > now)
    {
        uint64_t left = end - now;
        int ms = left > INT_MAX ? INT_MAX : (int)left;
        if (*delay < 0 || ms < *delay)
        {
            *delay = ms;
        }
    }
}


/* EN/RU: See message_lanes.h. / См. message_lanes.h. */
int styxrpc_message_lanes_next_delay(const StyxRpcMessageLanes *lanes, uint64_t now_ms)
{
    int delay = -1;
    if (!lanes || lanes->failed)
    {
        return delay;
    }
    for (size_t i = 0; i < lanes->capacity; ++i)
    {
        const LaneEpoch *tx = &lanes->tx[i];
        if (tx->id && !tx->tcp && tx->reply != LANE_READY && tx->reply != LANE_REFUSE)
        {
            future_delay(&delay, now_ms, tx->offered_ms, (uint64_t)lanes->config.idle_ms);
        }
    }
    if (lanes->probing && !lanes->probe_echoed)
    {
        future_delay(&delay, now_ms, lanes->probe_since, (uint64_t)lanes->config.idle_ms);
    }
    else if (!lanes->probing && !lanes->echo_pending && lanes->config.high_rtt_ms &&
             lanes->queued_records && lanes->probe_id != UINT64_MAX)
    {
        future_delay(&delay, now_ms, lanes->probe_next, 0);
    }
    size_t peer_capacity = lanes->advertised ? lanes->send_limit : 1;
    if (lanes->queued_records && lanes->tx_active < lanes->capacity &&
        lanes->tx_active < peer_capacity && lanes->outbound_id <= UINT64_MAX - 2)
    {
        for (size_t i = 0; i < lanes->config.tag_count; ++i)
        {
            const LaneTag *tag = &lanes->tags[i];
            if (!tag->head || tag->tx || tag->replay)
            {
                continue;
            }
            if (lanes->config.high_age_ms)
            {
                future_delay(&delay, now_ms, tag->head->queued_ms, lanes->config.high_age_ms);
            }
            if (lanes->config.high_age_ms || lanes->config.high_records ||
                lanes->config.high_rtt_ms || lanes->high_bytes)
            {
                future_delay(&delay, now_ms, tag->retry_after, 0);
            }
        }
    }
    return delay;
}


/* EN/RU: See message_lanes.h. / См. message_lanes.h. */
void styxrpc_message_lanes_close(StyxRpcMessageLanes *lanes)
{
    if (lanes)
    {
        for (size_t i = 0; i < lanes->capacity; ++i)
        {
            styxrpc_lanes_release(&lanes->tx[i]);
            styxrpc_lanes_release(&lanes->rx[i]);
            styxrpc_lanes_discard(lanes, lanes->tx[i].first_packet);
        }
        for (size_t i = 0; i < lanes->config.tag_count; ++i)
        {
            styxrpc_lanes_discard(lanes, lanes->tags[i].head);
            styxrpc_lanes_discard(lanes, lanes->tags[i].replay);
        }
        free(lanes->tx);
        free(lanes->rx);
        styxorderfree(lanes->order);
        free(lanes->tags);
        OPENSSL_cleanse(lanes->key, sizeof(lanes->key));
        free(lanes);
    }
}
