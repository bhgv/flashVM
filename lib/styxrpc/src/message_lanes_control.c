/* Copyright (c) 2026 bhgv
 * EN: Coordinate transport epochs, validate batches and preserve base delivery on lane failure.
 * RU: Согласовать эпохи транспорта, проверить пакеты и сохранить доставку по базе при сбое канала.
 */
#include "message_lanes_internal.h"
#include <stdlib.h>


/* EN: Write an unsigned integer in network byte order. The caller validates extent.
 * RU: Записать беззнаковое число в сетевом порядке. Длину проверяет вызывающий. */
static void encode(unsigned char *bytes, size_t size, uint64_t number)
{
    while (size)
    {
        bytes[--size] = (unsigned char)number;
        number >>= 8;
    }
}


/* EN: Read size bytes of an unsigned network integer. Input is borrowed for the call.
 * RU: Прочитать size байтов беззнакового числа. Вход заимствуется на время вызова. */
static uint64_t decode(const unsigned char *bytes, size_t size)
{
    uint64_t number = 0;
    for (size_t i = 0; i < size; ++i)
    {
        number = (number << 8) | bytes[i];
    }
    return number;
}


/* EN: Bind the controller to its first port, which must own all subsequent calls.
 * RU: Привязать контроллер к порту, из которого выполняются последующие вызовы. */
static int bind_port(StyxRpcMessageLanes *lanes, StyxRpcMessagePort *port)
{
    if (!port || lanes->failed || (lanes->port && lanes->port != port))
    {
        return 0;
    }
    lanes->port = port;
    return 1;
}


/* EN: Validate a new peer epoch and reserve bounded receiver storage, or schedule REFUSE.
 * RU: Проверить новую эпоху пары и выделить буфер приёмника либо подготовить REFUSE. */
static int invite(StyxRpcMessageLanes *lanes, const unsigned char *bytes, size_t size)
{
    if (size != LANE_INVITE_BYTES)
    {
        return 0;
    }
    uint64_t id = decode(bytes + 1, 8);
    uint32_t tag = (uint32_t)decode(bytes + 9, 4);
    uint64_t first = decode(bytes + 13, 8);
    uint32_t count = (uint32_t)decode(bytes + 21, 4);
    uint64_t length = decode(bytes + 25, 8);
    if (!id || (id & 1U) == lanes->config.side || !count || !length || count > length ||
        first > UINT64_MAX - count || styxrpc_lanes_index(lanes, tag) == lanes->config.tag_count)
    {
        return 0;
    }
    if (id <= lanes->inbound_id)
    {
        return 1;
    }
    LaneEpoch *rx = &lanes->rx;
    if (rx->id)
    {
        return 0;
    }
    lanes->inbound_id = id;
    *rx = (LaneEpoch){.id = id, .tag = tag, .first = first, .count = count, .reply = LANE_REFUSE};
    size_t records = count;
    if (length <= lanes->config.batch_bytes && count <= lanes->config.batch_records &&
        records < SIZE_MAX / sizeof(*rx->offsets))
    {
        rx->length = (size_t)length;
        rx->bytes = malloc(rx->length);
        rx->offsets = malloc((records + 1) * sizeof(*rx->offsets));
        if (rx->bytes && rx->offsets && styxrpc_lanes_tcp(lanes, rx, 0))
        {
            rx->credit = count <= lanes->config.reorder_window ? lanes->config.reorder_window - count + 1 : 0;
            rx->reply = LANE_READY;
        }
    }
    return 1;
}


/* EN: Accept a reply for the current outbound ID, or cancel the exact prepared inbound epoch.
 * RU: Применить ответ активной исходящей эпохи либо закрыть точную входящую эпоху. */
static int reply(StyxRpcMessageLanes *lanes, const unsigned char *bytes, size_t size)
{
    if (size != LANE_REPLY_BYTES)
    {
        return 0;
    }
    uint64_t id = decode(bytes + 1, 8);
    uint32_t credit = (uint32_t)decode(bytes + 9, 4);
    if (!id || (bytes[0] != LANE_READY && credit))
    {
        return 0;
    }
    if (bytes[0] == LANE_DROP)
    {
        if ((id & 1U) == lanes->config.side || id > lanes->inbound_id)
        {
            return 0;
        }
        if (id == lanes->rx.id)
        {
            styxrpc_lanes_release(&lanes->rx);
            lanes->rx = (LaneEpoch){0};
        }
        return 1;
    }
    if ((id & 1U) != lanes->config.side || id > lanes->outbound_id)
    {
        return 0;
    }
    LaneEpoch *tx = &lanes->tx;
    if (id != tx->id || tx->fallback)
    {
        return 1;
    }
    if (tx->reply)
    {
        return 0;
    }
    tx->reply = bytes[0];
    tx->credit = credit;
    return 1;
}


/* EN: Save a valid peer probe or mark the exact outstanding reply for the owner clock.
 * RU: Сохранить допустимый замер пары либо отметить точный ответ для часов владельца. */
static int observe_probe(StyxRpcMessageLanes *lanes, const unsigned char *bytes, size_t size)
{
    if (size != LANE_REPLY_BYTES || decode(bytes + 9, 4))
    {
        return 0;
    }
    uint64_t id = decode(bytes + 1, 8);
    if (!id)
    {
        return 0;
    }
    if (bytes[0] == LANE_PROBE)
    {
        if (id > lanes->peer_probe)
        {
            lanes->peer_probe = id;
            lanes->echo_pending = 1;
        }
        return 1;
    }
    if (lanes->probing && id == lanes->probe_id)
    {
        lanes->probe_echoed = 1;
    }
    return id <= lanes->probe_id;
}


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
int styxrpc_lanes_recv(StyxRpcMessagePort *port, void *context, const void *payload, size_t size)
{
    StyxRpcMessageLanes *lanes = context;
    const unsigned char *bytes = payload;
    if (!size || !bind_port(lanes, port))
    {
        return 0;
    }
    int good = 0;
    switch (bytes[0])
    {
    case LANE_DATA:
        good = styxrpc_lanes_deliver(lanes, bytes + 1, size - 1);
        break;
    case LANE_INVITE:
        good = invite(lanes, bytes, size);
        break;
    case LANE_READY:
    case LANE_REFUSE:
    case LANE_DROP:
        good = reply(lanes, bytes, size);
        break;
    case LANE_PROBE:
    case LANE_ECHO:
        good = observe_probe(lanes, bytes, size);
        break;
    }
    lanes->failed = !good;
    return good;
}


/* EN: Forward owner-side completion from a bulk control callback.
 * RU: Обслужить завершение в потоке владельца из колбэка управления TCP. */
static StyxRpcStatus receive_step(StyxRpcMessageLanes *lanes);


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
int styxrpc_lanes_tcp_recv(StyxRpcMessagePort *port, void *context, const void *payload, size_t size)
{
    StyxRpcMessageLanes *lanes = context;
    StyxRpcBulkRecord record;
    if (!bind_port(lanes, port) || !styxrpc_bulk_control_read(payload, size, &record))
    {
        return 0;
    }
    int own = (record.id & 1U) == lanes->config.side;
    LaneEpoch *epoch = own ? &lanes->tx : &lanes->rx;
    if (record.id == epoch->id && epoch->tcp)
    {
        int good = styxrpc_bulk_tcp_control_recv(port, epoch->tcp, payload, size) &&
            (own || receive_step(lanes) != STYXRPC_INVALID);
        lanes->failed = !good;
        return good;
    }
    return record.id <= (own ? lanes->outbound_id : lanes->inbound_id) &&
        (record.action == STYXRPC_BULK_ABORT || record.action == STYXRPC_BULK_DONE);
}


/* EN: Queue an invitation or a response on the already bound base port.
 * RU: Поставить предложение или ответ в очередь привязанного основного порта. */
static StyxRpcStatus signal_epoch(StyxRpcMessageLanes *lanes, LaneEpoch *epoch, unsigned action)
{
    unsigned char bytes[LANE_INVITE_BYTES];
    bytes[0] = (unsigned char)action;
    encode(bytes + 1, 8, epoch->id);
    size_t size = LANE_REPLY_BYTES;
    if (action == LANE_INVITE)
    {
        encode(bytes + 9, 4, epoch->tag);
        encode(bytes + 13, 8, epoch->first);
        encode(bytes + 21, 4, epoch->count);
        encode(bytes + 25, 8, epoch->length);
        size = LANE_INVITE_BYTES;
    }
    else
    {
        encode(bytes + 9, 4, action == LANE_READY ? epoch->credit : 0);
    }
    return styxrpc_message_send(lanes->port, STYXRPC_MESSAGE_LANES_TYPE, STYXRPC_MESSAGE_LANES_VERSION,
        bytes, size);
}


/* EN: Feed the validated frame extents prepared by the finished data worker.
 * RU: Передать готовые границы записей, проверенные завершённым работником. */
static int dispatch(StyxRpcMessageLanes *lanes, const LaneEpoch *epoch)
{
    for (uint32_t i = 0; i < epoch->count; ++i)
    {
        size_t start = epoch->offsets[i];
        size_t extent = epoch->offsets[i + 1] - start;
        if (!styxrpc_lanes_order(lanes, epoch->tag, epoch->bytes + start, extent))
        {
            return 0;
        }
    }
    return 1;
}


/* EN: Accept or refuse a peer epoch. Join a completed receiver before publishing its bytes.
 * RU: Принять или отклонить эпоху пары. Перед выдачей байтов дождаться работника. */
static StyxRpcStatus receive_step(StyxRpcMessageLanes *lanes)
{
    LaneEpoch *rx = &lanes->rx;
    if (!rx->id)
    {
        return STYXRPC_MORE;
    }
    if (!rx->announced)
    {
        StyxRpcStatus queued = signal_epoch(lanes, rx, rx->reply);
        if (queued == STYXRPC_OK)
        {
            rx->announced = 1;
            if (rx->reply == LANE_REFUSE)
            {
                styxrpc_lanes_release(rx);
                *rx = (LaneEpoch){0};
            }
        }
        return queued;
    }
    StyxRpcStatus status = styxrpc_bulk_tcp_step(rx->tcp, lanes->port);
    if (status == STYXRPC_MORE)
    {
        return status;
    }
    styxrpc_bulk_tcp_close(rx->tcp);
    rx->tcp = NULL;
    int good = status != STYXRPC_OK || dispatch(lanes, rx);
    styxrpc_lanes_release(rx);
    *rx = (LaneEpoch){0};
    return good ? STYXRPC_OK : STYXRPC_INVALID;
}


/* EN: Retire the transport and keep exact pending packets for replay on the base.
 * RU: Закрыть транспорт и сохранить точные записи для повтора по базе. */
static void use_base(StyxRpcMessageLanes *lanes, uint64_t now_ms)
{
    LaneEpoch *tx = &lanes->tx;
    styxrpc_lanes_release(tx);
    tx->fallback = 1;
    tx->credit = 0;
    lanes->retry_after = now_ms > UINT64_MAX - lanes->config.retry_ms ?
        UINT64_MAX : now_ms + lanes->config.retry_ms;
}


/* EN: Offer one queued burst, start only after READY and fall back after failure or refusal.
 * RU: Предложить передачу пакета, запустить после READY и перейти на базу при сбое или отказе. */
static StyxRpcStatus send_step(StyxRpcMessageLanes *lanes, uint64_t now_ms)
{
    LaneEpoch *tx = &lanes->tx;
    if (!tx->id)
    {
        return STYXRPC_MORE;
    }
    if (tx->fallback)
    {
        if (!tx->first_packet)
        {
            *tx = (LaneEpoch){0};
        }
        return STYXRPC_MORE;
    }
    if (!tx->announced)
    {
        StyxRpcStatus queued = signal_epoch(lanes, tx, LANE_INVITE);
        if (queued == STYXRPC_OK)
        {
            tx->announced = 1;
            tx->offered_ms = now_ms;
        }
        return queued;
    }
    if (tx->reply == LANE_REFUSE)
    {
        use_base(lanes, now_ms);
        return STYXRPC_OK;
    }
    if (!tx->tcp)
    {
        if (tx->reply == LANE_READY)
        {
            if (styxrpc_lanes_tcp(lanes, tx, 1))
            {
                return STYXRPC_OK;
            }
        }
        else if (now_ms < tx->offered_ms || now_ms - tx->offered_ms < (uint64_t)lanes->config.idle_ms)
        {
            return STYXRPC_MORE;
        }
        StyxRpcStatus queued = signal_epoch(lanes, tx, LANE_DROP);
        if (queued == STYXRPC_OK)
        {
            use_base(lanes, now_ms);
        }
        return queued;
    }
    StyxRpcStatus status = styxrpc_bulk_tcp_step(tx->tcp, lanes->port);
    if (status == STYXRPC_OK)
    {
        styxrpc_lanes_release(tx);
        styxrpc_lanes_discard(lanes, tx->first_packet);
        *tx = (LaneEpoch){0};
    }
    else if (status != STYXRPC_MORE)
    {
        use_base(lanes, now_ms);
    }
    return status == STYXRPC_MORE ? status : STYXRPC_OK;
}


/* EN: Add a timing interval without wrapping the supplied monotonic clock.
 * RU: Прибавить интервал без переполнения монотонного времени. */
static uint64_t deadline(uint64_t time, uint64_t interval)
{
    return time > UINT64_MAX - interval ? UINT64_MAX : time + interval;
}


/* EN: Echo peer probes and measure base-port queue-to-reply time for this owner.
 * RU: Подтвердить замеры пары и измерить время от постановки до ответа основного порта. */
static StyxRpcStatus probe_step(StyxRpcMessageLanes *lanes, uint64_t now_ms)
{
    if (lanes->probing && now_ms >= lanes->probe_since &&
        (lanes->probe_echoed || now_ms - lanes->probe_since >= (uint64_t)lanes->config.idle_ms))
    {
        if (lanes->probe_echoed)
        {
            lanes->rtt_ms = now_ms - lanes->probe_since;
            lanes->rtt_until = deadline(now_ms, lanes->config.probe_interval_ms + (uint64_t)lanes->config.idle_ms);
        }
        lanes->probing = 0;
        lanes->probe_echoed = 0;
        lanes->probe_next = deadline(now_ms, lanes->config.probe_interval_ms);
    }
    if (lanes->echo_pending)
    {
        LaneEpoch echo = {.id = lanes->peer_probe};
        StyxRpcStatus queued = signal_epoch(lanes, &echo, LANE_ECHO);
        if (queued == STYXRPC_OK)
        {
            lanes->echo_pending = 0;
        }
        return queued;
    }
    if (!lanes->config.high_rtt_ms || lanes->probing || !lanes->queued_records ||
        now_ms < lanes->probe_next || lanes->probe_id == UINT64_MAX)
    {
        return STYXRPC_MORE;
    }
    LaneEpoch probe = {.id = lanes->probe_id + 1};
    StyxRpcStatus queued = signal_epoch(lanes, &probe, LANE_PROBE);
    if (queued == STYXRPC_OK)
    {
        lanes->probe_id = probe.id;
        lanes->probe_since = now_ms;
        lanes->probing = 1;
    }
    return queued;
}


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
StyxRpcStatus styxrpc_lanes_control(StyxRpcMessageLanes *lanes, uint64_t now_ms)
{
    StyxRpcStatus received = receive_step(lanes);
    if (received == STYXRPC_INVALID)
    {
        return received;
    }
    StyxRpcStatus sent = send_step(lanes, now_ms);
    if (sent == STYXRPC_INVALID)
    {
        return sent;
    }
    StyxRpcStatus probe = probe_step(lanes, now_ms);
    if (probe == STYXRPC_INVALID)
    {
        return probe;
    }
    return received == STYXRPC_OK || sent == STYXRPC_OK || probe == STYXRPC_OK ? STYXRPC_OK : STYXRPC_MORE;
}
