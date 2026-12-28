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


/* EN: Retire an admitted receive epoch after its worker exits, releasing its exact budget.
 * RU: Закрыть принятую эпоху после выхода работника и вернуть её бюджет. */
static void retire_rx(StyxRpcMessageLanes *lanes, LaneEpoch *rx)
{
    LaneTag *tag = styxrpc_lanes_tag(lanes, rx->tag);
    if (tag->rx == rx)
    {
        tag->rx = NULL;
    }
    lanes->receive_bytes -= rx->length;
    styxrpc_lanes_release(rx);
    *rx = (LaneEpoch){0};
}


/* EN: Reserve staging for one tag if its batch fits the remaining incoming byte budget.
 * RU: Выделить входной буфер тега, если пакет помещается в оставшийся бюджет. */
static void stage_rx(StyxRpcMessageLanes *lanes, LaneEpoch *rx, LaneTag *tag, uint64_t length)
{
    size_t records = rx->count;
    if (tag->rx || length > lanes->config.batch_bytes || rx->count > lanes->config.batch_records ||
        length > lanes->receive_limit - lanes->receive_bytes || records >= SIZE_MAX / sizeof(*rx->offsets))
    {
        return;
    }
    rx->length = (size_t)length;
    rx->bytes = malloc(rx->length);
    rx->offsets = malloc((records + 1) * sizeof(*rx->offsets));
    if (rx->bytes && rx->offsets && styxrpc_lanes_tcp(lanes, rx, 0))
    {
        lanes->receive_bytes += rx->length;
        rx->credit = rx->count <= lanes->config.reorder_window ? lanes->config.reorder_window - rx->count + 1 : 0;
        rx->reply = LANE_READY;
        tag->rx = rx;
    }
    else
    {
        styxrpc_lanes_release(rx);
        rx->length = 0;
    }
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
    LaneTag *stream = styxrpc_lanes_tag(lanes, tag);
    if (!id || (id & 1U) == lanes->config.side || !count || !length || count > length ||
        first > UINT64_MAX - count || !stream)
    {
        return 0;
    }
    if (id <= lanes->inbound_id)
    {
        return 1;
    }
    size_t allowed = lanes->advertised && lanes->peer_limit_seen ? lanes->capacity : 1;
    LaneEpoch *rx = styxrpc_lanes_epoch(lanes->rx, allowed, 0);
    if (!rx)
    {
        return 0;
    }
    lanes->inbound_id = id;
    *rx = (LaneEpoch){.id = id, .tag = tag, .first = first, .count = count, .reply = LANE_REFUSE};
    stage_rx(lanes, rx, stream, length);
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
        LaneEpoch *rx = styxrpc_lanes_epoch(lanes->rx, lanes->capacity, id);
        if (rx)
        {
            retire_rx(lanes, rx);
        }
        return 1;
    }
    if ((id & 1U) != lanes->config.side || id > lanes->outbound_id)
    {
        return 0;
    }
    LaneEpoch *tx = styxrpc_lanes_epoch(lanes->tx, lanes->capacity, id);
    if (!tx)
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
static StyxRpcStatus receive_step(StyxRpcMessageLanes *lanes, LaneEpoch *rx);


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
    LaneEpoch *epoch = styxrpc_lanes_epoch(own ? lanes->tx : lanes->rx, lanes->capacity, record.id);
    if (epoch && epoch->tcp)
    {
        int good = styxrpc_bulk_tcp_control_recv(port, epoch->tcp, payload, size) &&
            (own || receive_step(lanes, epoch) != STYXRPC_INVALID);
        lanes->failed = !good;
        return good;
    }
    return record.id <= (own ? lanes->outbound_id : lanes->inbound_id) &&
        (record.action == STYXRPC_BULK_ABORT || record.action == STYXRPC_BULK_DONE);
}


/* EN: Queue an invitation or a response on the already bound base port.
 * RU: Поставить предложение или ответ в очередь привязанного основного порта. */
static StyxRpcStatus signal_epoch(StyxRpcMessageLanes *lanes, const LaneEpoch *epoch, unsigned action)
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


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
StyxRpcStatus styxrpc_lanes_offer(StyxRpcMessageLanes *lanes, const LaneEpoch *epoch)
{
    return signal_epoch(lanes, epoch, LANE_INVITE);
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
static StyxRpcStatus receive_step(StyxRpcMessageLanes *lanes, LaneEpoch *rx)
{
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
                retire_rx(lanes, rx);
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
    retire_rx(lanes, rx);
    return good ? STYXRPC_OK : STYXRPC_INVALID;
}


/* EN: Retire an outbound slot and hand off its original packets to the tag or free them.
 * RU: Освободить исходящий слот, передать его записи тегу для повтора либо удалить. */
static void retire_tx(StyxRpcMessageLanes *lanes, LaneEpoch *tx, int replay, uint64_t now_ms)
{
    LaneTag *tag = styxrpc_lanes_tag(lanes, tx->tag);
    styxrpc_lanes_release(tx);
    if (replay)
    {
        tag->replay = tx->first_packet;
        tag->retry_after = now_ms > UINT64_MAX - lanes->config.retry_ms ?
            UINT64_MAX : now_ms + lanes->config.retry_ms;
    }
    else
    {
        styxrpc_lanes_discard(lanes, tx->first_packet);
    }
    tag->tx = NULL;
    --lanes->tx_active;
    *tx = (LaneEpoch){0};
}


/* EN: Start an offered lane only after READY and fall back after failure or refusal.
 * RU: Запустить предложенный канал после READY либо перейти на базу при сбое или отказе. */
static StyxRpcStatus send_step(StyxRpcMessageLanes *lanes, LaneEpoch *tx, uint64_t now_ms)
{
    if (!tx->id)
    {
        return STYXRPC_MORE;
    }
    if (tx->reply == LANE_REFUSE)
    {
        retire_tx(lanes, tx, 1, now_ms);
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
            retire_tx(lanes, tx, 1, now_ms);
        }
        return queued;
    }
    StyxRpcStatus status = styxrpc_bulk_tcp_step(tx->tcp, lanes->port);
    if (status != STYXRPC_MORE)
    {
        retire_tx(lanes, tx, status != STYXRPC_OK, now_ms);
        return STYXRPC_OK;
    }
    return status;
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
    StyxRpcStatus parallel = styxrpc_lanes_parallel_step(lanes);
    if (parallel == STYXRPC_INVALID)
    {
        return parallel;
    }
    int progressed = parallel == STYXRPC_OK;
    for (size_t i = 0; i < lanes->capacity; ++i)
    {
        StyxRpcStatus received = receive_step(lanes, &lanes->rx[i]);
        if (received == STYXRPC_INVALID)
        {
            return received;
        }
        StyxRpcStatus sent = send_step(lanes, &lanes->tx[i], now_ms);
        if (sent == STYXRPC_INVALID)
        {
            return sent;
        }
        progressed = progressed || received == STYXRPC_OK || sent == STYXRPC_OK;
    }
    StyxRpcStatus probe = probe_step(lanes, now_ms);
    if (probe == STYXRPC_INVALID)
    {
        return probe;
    }
    return progressed || probe == STYXRPC_OK ? STYXRPC_OK : STYXRPC_MORE;
}
