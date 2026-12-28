/* Copyright (c) 2026 bhgv
 * EN: Negotiate multiple simultaneous lanes without sending an unknown record to a single-lane peer.
 * RU: Согласовать несколько одновременных каналов без отправки неизвестной записи старому узлу.
 */
#include "message_lanes_internal.h"
#include "message_internal.h"
#include <stdlib.h>
#include <string.h>


/* EN: Check the fixed peer registry before sending the optional capability record.
 * RU: Проверить неизменный реестр пары перед отправкой необязательной записи. */
static int peer_supports(const StyxRpcMessagePort *port)
{
    const FVM_SBindings *bindings = &port->incoming;
    for (size_t i = 0; i < bindings->count; ++i)
    {
        const FVM_SBinding *entry = &bindings->slots[i];
        if (entry->version == STYXRPC_MESSAGE_LANES_PARALLEL_VERSION &&
            !strcmp(entry->type, STYXRPC_MESSAGE_LANES_PARALLEL_TYPE))
        {
            return 1;
        }
    }
    return 0;
}


/* EN: Admit one positive peer limit on the bound owner, with exact repeats allowed.
 * RU: Принять один положительный лимит от пары. Точный повтор допустим. */
static int receive_limit(StyxRpcMessagePort *port, void *context, const void *payload, size_t size)
{
    StyxRpcMessageLanes *lanes = context;
    const unsigned char *bytes = payload;
    if (size != 4 || !lanes->parallel || lanes->failed || (lanes->port && lanes->port != port))
    {
        return 0;
    }
    uint32_t number = ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
        ((uint32_t)bytes[2] << 8) | bytes[3];
    if (!number || (lanes->peer_limit_seen && lanes->send_limit != number))
    {
        return 0;
    }
    lanes->port = port;
    lanes->peer_limit_seen = 1;
    lanes->peer_parallel = 1;
    lanes->send_limit = number;
    return 1;
}


/* EN/RU: See message_lanes.h. / См. message_lanes.h. */
int styxrpc_message_lanes_parallel(StyxRpcMessageLanes *lanes, uint32_t max_lanes,
    size_t receive_bytes, uint32_t send_tag, StyxRpcMessageType *capability)
{
    if (!lanes || lanes->port || lanes->parallel || !max_lanes || !receive_bytes ||
        !send_tag || !capability)
    {
        return 0;
    }
    size_t capacity = max_lanes < lanes->config.tag_count ? max_lanes : lanes->config.tag_count;
    if (capacity > SIZE_MAX / sizeof(LaneEpoch))
    {
        return 0;
    }
    LaneEpoch *tx = calloc(capacity, sizeof(*tx));
    LaneEpoch *rx = calloc(capacity, sizeof(*rx));
    if (!tx || !rx)
    {
        free(tx);
        free(rx);
        return 0;
    }
    free(lanes->tx);
    free(lanes->rx);
    lanes->tx = tx;
    lanes->rx = rx;
    lanes->capacity = capacity;
    lanes->receive_limit = receive_bytes;
    lanes->parallel = 1;
    *capability = (StyxRpcMessageType){STYXRPC_MESSAGE_LANES_PARALLEL_TYPE,
        STYXRPC_MESSAGE_LANES_PARALLEL_VERSION, send_tag, receive_limit, lanes};
    return 1;
}


/* EN/RU: See message_lanes_internal.h. / См. message_lanes_internal.h. */
StyxRpcStatus styxrpc_lanes_parallel_step(StyxRpcMessageLanes *lanes)
{
    if (!lanes->parallel || lanes->advertised || !lanes->port->bound)
    {
        return STYXRPC_MORE;
    }
    if (!lanes->peer_parallel)
    {
        lanes->peer_parallel = peer_supports(lanes->port) ? 1 : -1;
    }
    if (lanes->peer_parallel < 0)
    {
        return STYXRPC_MORE;
    }
    uint32_t limit = (uint32_t)lanes->capacity;
    const unsigned char body[] = {(unsigned char)(limit >> 24), (unsigned char)(limit >> 16),
        (unsigned char)(limit >> 8), (unsigned char)limit};
    StyxRpcStatus status = styxrpc_message_send(lanes->port, STYXRPC_MESSAGE_LANES_PARALLEL_TYPE,
        STYXRPC_MESSAGE_LANES_PARALLEL_VERSION, body, sizeof(body));
    if (status == STYXRPC_OK)
    {
        lanes->advertised = 1;
    }
    return status;
}
