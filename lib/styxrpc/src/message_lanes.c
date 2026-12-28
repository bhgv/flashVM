/* Copyright (c) 2026 bhgv
 * EN: Queue application records, select extra-lane batches and dispatch ordered messages.
 * RU: Ставить записи в очередь, выделять пакеты для отдельного канала и доставлять их по порядку.
 */
#include "message_lanes_internal.h"
#include <arpa/inet.h>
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
        config->tag_count > SIZE_MAX / sizeof(uint64_t) || config->idle_ms <= 0 ||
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
    lanes->tail = &lanes->head;
    lanes->tags = malloc(config->tag_count * sizeof(*lanes->tags));
    lanes->ordinals = calloc(config->tag_count, sizeof(*lanes->ordinals));
    lanes->order = styxordercreate(LANE_RECORD_LIMIT, config->reorder_window);
    if (!lanes->tags || !lanes->ordinals || !lanes->order)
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
    memcpy(lanes->tags, config->tags, config->tag_count * sizeof(*lanes->tags));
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
size_t styxrpc_lanes_index(const StyxRpcMessageLanes *lanes, uint32_t tag)
{
    size_t i = 0;
    while (i < lanes->config.tag_count && lanes->tags[i] != tag)
    {
        ++i;
    }
    return i;
}


/* EN/RU: See message_lanes.h. / См. message_lanes.h. */
StyxRpcStatus styxrpc_message_lanes_send(StyxRpcMessageLanes *lanes, uint32_t tag,
    const void *bytes, size_t size, uint64_t now_ms)
{
    if (!lanes || lanes->failed || (!bytes && size) || size > LANE_BODY_MAX)
    {
        return STYXRPC_INVALID;
    }
    size_t index = styxrpc_lanes_index(lanes, tag);
    if (index == lanes->config.tag_count || lanes->ordinals[index] == UINT64_MAX)
    {
        return STYXRPC_INVALID;
    }
    uint64_t ordinal = lanes->ordinals[index];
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
    *packet = (LanePacket){.queued_ms = now_ms, .ordinal = ordinal, .tag = tag, .size = used};
    memcpy(packet->bytes, frame, used);
    *lanes->tail = packet;
    lanes->tail = &packet->next;
    lanes->queued_bytes += used;
    ++lanes->queued_records;
    ++lanes->ordinals[index];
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
        styxrpc_lanes_index(lanes, (uint32_t)frame.record.tag) == lanes->config.tag_count)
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


/* EN: Detach an immutable prefix of one tag without copying payload bytes on the owner.
 * RU: Отсоединить неизменный префикс одного тега без копирования данных владельцем. */
static int select_batch(StyxRpcMessageLanes *lanes, uint64_t now_ms)
{
    LanePacket *first = lanes->head;
    if (!first || lanes->tx.id || lanes->outbound_id > UINT64_MAX - 2 || now_ms < lanes->retry_after)
    {
        return 0;
    }
    int count_pressure = lanes->config.high_records && lanes->queued_records >= lanes->config.high_records;
    int age_pressure = lanes->config.high_age_ms && now_ms >= first->queued_ms &&
        now_ms - first->queued_ms >= lanes->config.high_age_ms;
    int rtt_pressure = lanes->config.high_rtt_ms && now_ms <= lanes->rtt_until &&
        lanes->rtt_ms >= lanes->config.high_rtt_ms;
    if (!count_pressure && !age_pressure && !rtt_pressure)
    {
        return 0;
    }
    LanePacket *last = NULL;
    size_t length = 0;
    uint32_t count = 0;
    for (LanePacket *packet = first; packet && packet->tag == first->tag &&
         count < lanes->config.batch_records && packet->size <= lanes->config.batch_bytes - length;
         packet = packet->next)
    {
        last = packet;
        length += packet->size;
        ++count;
    }
    if (!last)
    {
        return 0;
    }
    lanes->outbound_id += 2;
    lanes->head = last->next;
    last->next = NULL;
    if (!lanes->head)
    {
        lanes->tail = &lanes->head;
    }
    lanes->queued_records -= count;
    lanes->tx = (LaneEpoch){.id = lanes->outbound_id, .first = first->ordinal, .tag = first->tag,
        .count = count, .length = length, .first_packet = first};
    return 1;
}


/* EN: Queue a replay packet or a fresh packet whose tag has carrier credit.
 * RU: Поставить в очередь повтор либо свежую запись тега с доступным кредитом. */
static StyxRpcStatus send_base(StyxRpcMessageLanes *lanes)
{
    LaneEpoch *tx = &lanes->tx;
    LanePacket **slot = &lanes->head;
    if (tx->fallback && tx->first_packet)
    {
        slot = &tx->first_packet;
    }
    else if (tx->id && !tx->credit)
    {
        if (tx->bypass)
        {
            slot = tx->bypass;
        }
        while (*slot && (*slot)->tag == tx->tag)
        {
            slot = &(*slot)->next;
        }
        tx->bypass = slot;
    }
    else
    {
        tx->bypass = NULL;
    }
    LanePacket *packet = *slot;
    if (!packet)
    {
        return STYXRPC_MORE;
    }
    StyxRpcStatus status = styxrpc_lanes_base(lanes, packet);
    if (status == STYXRPC_OK)
    {
        *slot = packet->next;
        if (!tx->fallback || slot != &tx->first_packet)
        {
            if (lanes->tail == &packet->next)
            {
                lanes->tail = slot;
            }
            --lanes->queued_records;
            if (tx->id && packet->tag == tx->tag)
            {
                --tx->credit;
            }
        }
        packet->next = NULL;
        styxrpc_lanes_discard(lanes, packet);
    }
    return status;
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
    StyxRpcStatus sent = STYXRPC_MORE;
    int selected = 0;
    if (control != STYXRPC_INVALID)
    {
        selected = select_batch(lanes, now_ms);
        sent = send_base(lanes);
    }
    if (control == STYXRPC_INVALID || sent == STYXRPC_INVALID)
    {
        lanes->failed = 1;
        return STYXRPC_INVALID;
    }
    return selected || control == STYXRPC_OK || sent == STYXRPC_OK ? STYXRPC_OK : STYXRPC_MORE;
}


/* EN/RU: See message_lanes.h. / См. message_lanes.h. */
void styxrpc_message_lanes_close(StyxRpcMessageLanes *lanes)
{
    if (lanes)
    {
        styxrpc_lanes_release(&lanes->tx);
        styxrpc_lanes_release(&lanes->rx);
        styxrpc_lanes_discard(lanes, lanes->head);
        styxrpc_lanes_discard(lanes, lanes->tx.first_packet);
        styxorderfree(lanes->order);
        free(lanes->tags);
        free(lanes->ordinals);
        OPENSSL_cleanse(lanes->key, sizeof(lanes->key));
        free(lanes);
    }
}
