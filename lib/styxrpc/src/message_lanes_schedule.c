/* Copyright (c) 2026 bhgv
 * EN: Select batches and base frames fairly across independent application tags.
 * RU: Справедливо выбирать пакеты и записи основного порта по отдельным тегам.
 */
#include "message_lanes_internal.h"


/* EN: Advance an index once through the fixed tag array.
 * RU: Продвинуть индекс на один тег в кольцевом обходе. */
static size_t next_tag(const StyxRpcMessageLanes *lanes, size_t index)
{
    return index + 1 == lanes->config.tag_count ? 0 : index + 1;
}


/* EN: Offer one immutable tag prefix before detaching its packets. Assign the
 * next epoch only after base admission, preserving invitation order across slots.
 * RU: Предложить неизменный префикс тега до отделения записей. Назначить эпоху
 * после приёма основным портом, сохраняя порядок предложений.
 */
static StyxRpcStatus offer(StyxRpcMessageLanes *lanes, LaneTag *tag, uint64_t now_ms)
{
    LaneEpoch *slot = styxrpc_lanes_epoch(lanes->tx, lanes->capacity, 0);
    LaneEpoch candidate = {.id = lanes->outbound_id + 2, .first = tag->head->ordinal,
        .tag = tag->id, .first_packet = tag->head, .offered_ms = now_ms};
    LanePacket *last = NULL;
    for (LanePacket *packet = tag->head; packet && candidate.count < lanes->config.batch_records &&
         packet->size <= lanes->config.batch_bytes - candidate.length; packet = packet->next)
    {
        last = packet;
        candidate.length += packet->size;
        ++candidate.count;
    }
    if (!last || !slot)
    {
        return STYXRPC_MORE;
    }
    StyxRpcStatus queued = styxrpc_lanes_offer(lanes, &candidate);
    if (queued == STYXRPC_OK)
    {
        lanes->outbound_id = candidate.id;
        tag->head = last->next;
        last->next = NULL;
        if (!tag->head)
        {
            tag->tail = &tag->head;
        }
        lanes->queued_records -= candidate.count;
        *slot = candidate;
        tag->tx = slot;
        ++lanes->tx_active;
    }
    return queued;
}


/* EN: Examine only the eligible prefix of this tag: unrelated tiny messages
 * must not pressure it, and an unfit packet must not cause futile invitations.
 * RU: Проверить только допустимый префикс тега: чужие мелкие сообщения
 * не создают давление, пакет вне бюджета не вызывает пустых предложений. */
static int size_pressure(const StyxRpcMessageLanes *lanes, const LaneTag *tag)
{
    if (!lanes->high_bytes)
    {
        return 0;
    }
    size_t total = 0;
    uint32_t count = 0;
    for (const LanePacket *packet = tag->head; packet && count < lanes->config.batch_records &&
        packet->size <= lanes->config.batch_bytes - total; packet = packet->next, ++count)
    {
        total += packet->size;
        if (total >= lanes->high_bytes)
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Fill negotiated capacity with distinct ready tags in round-robin order.
 * RU: Заполнить согласованное число каналов готовыми тегами в кольцевом порядке. */
static StyxRpcStatus schedule_batches(StyxRpcMessageLanes *lanes, uint64_t now_ms)
{
    if (!lanes->queued_records)
    {
        return STYXRPC_MORE;
    }
    int count_pressure = lanes->config.high_records && lanes->queued_records >= lanes->config.high_records;
    int rtt_pressure = lanes->config.high_rtt_ms && now_ms <= lanes->rtt_until &&
        lanes->rtt_ms >= lanes->config.high_rtt_ms;
    if (!count_pressure && !rtt_pressure && !lanes->config.high_age_ms && !lanes->high_bytes)
    {
        return STYXRPC_MORE;
    }
    size_t index = lanes->batch_next;
    size_t peer_capacity = lanes->advertised ? lanes->send_limit : 1;
    int progressed = 0;
    for (size_t checked = 0; checked < lanes->config.tag_count && lanes->tx_active < lanes->capacity &&
         lanes->tx_active < peer_capacity && lanes->outbound_id <= UINT64_MAX - 2; ++checked)
    {
        LaneTag *tag = &lanes->tags[index];
        index = next_tag(lanes, index);
        if (!tag->head || tag->tx || tag->replay || now_ms < tag->retry_after)
        {
            continue;
        }
        int age_pressure = lanes->config.high_age_ms && now_ms >= tag->head->queued_ms &&
            now_ms - tag->head->queued_ms >= lanes->config.high_age_ms;
        if ((count_pressure && tag->head->next) || age_pressure || rtt_pressure || size_pressure(lanes, tag))
        {
            StyxRpcStatus queued = offer(lanes, tag, now_ms);
            if (queued == STYXRPC_INVALID)
            {
                return queued;
            }
            if (queued == STYXRPC_OK)
            {
                lanes->batch_next = index;
                progressed = 1;
            }
        }
    }
    return progressed ? STYXRPC_OK : STYXRPC_MORE;
}


/* EN: Send one packet from an eligible tag. Replay takes priority only for that tag.
 * RU: Отправить одну запись допустимого тега. Повтор имеет приоритет только внутри тега. */
static StyxRpcStatus schedule_base(StyxRpcMessageLanes *lanes)
{
    size_t index = lanes->base_next;
    for (size_t checked = 0; checked < lanes->config.tag_count; ++checked)
    {
        LaneTag *tag = &lanes->tags[index];
        index = next_tag(lanes, index);
        LanePacket **slot = tag->replay ? &tag->replay : &tag->head;
        if (!*slot || (tag->tx && !tag->tx->credit))
        {
            continue;
        }
        LanePacket *packet = *slot;
        StyxRpcStatus queued = styxrpc_lanes_base(lanes, packet);
        if (queued == STYXRPC_OK)
        {
            *slot = packet->next;
            if (slot == &tag->head)
            {
                if (!tag->head)
                {
                    tag->tail = &tag->head;
                }
                --lanes->queued_records;
                if (tag->tx)
                {
                    --tag->tx->credit;
                }
            }
            lanes->base_next = index;
            packet->next = NULL;
            styxrpc_lanes_discard(lanes, packet);
            return STYXRPC_OK;
        }
        if (queued == STYXRPC_INVALID)
        {
            return queued;
        }
    }
    return STYXRPC_MORE;
}


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
StyxRpcStatus styxrpc_lanes_schedule(StyxRpcMessageLanes *lanes, uint64_t now_ms)
{
    StyxRpcStatus batches = schedule_batches(lanes, now_ms);
    if (batches == STYXRPC_INVALID)
    {
        return batches;
    }
    StyxRpcStatus base = schedule_base(lanes);
    return base == STYXRPC_MORE ? batches : base;
}
