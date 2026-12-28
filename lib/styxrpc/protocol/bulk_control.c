/* Copyright (c) 2026 bhgv
 * EN: Version 1 of the one-shot bulk stream lifecycle on UniBus.
 * RU: Версия 1 жизненного цикла разового потока данных по UniBus.
 */
#include "styxrpc/bulk_control.h"
#include "styxrpc/messages.h"


/* EN: Validate the borrowed record's canonical payload shape. Return 1 if valid.
 * RU: Проверить канонический вид заимствованной записи. Вернуть 1 при успехе. */
static int valid(const StyxRpcBulkRecord *record)
{
    if (!record || !record->id)
    {
        return 0;
    }
    switch (record->action)
    {
    case STYXRPC_BULK_OFFER:
        return !record->endpoint && record->transports &&
            !(record->transports & ~(STYXRPC_BULK_TCP | STYXRPC_BULK_LOCAL_FIFO));
    case STYXRPC_BULK_ACCEPT:
        return record->endpoint &&
            ((record->transports == STYXRPC_BULK_TCP && record->endpoint <= UINT16_MAX) ||
                record->transports == STYXRPC_BULK_LOCAL_FIFO);
    case STYXRPC_BULK_FINISH:
    case STYXRPC_BULK_DONE:
        return !record->endpoint && !record->transports;
    case STYXRPC_BULK_ABORT:
        return !record->endpoint && !record->transports && !record->length;
    }
    return 0;
}


/* EN: Write value into exactly width bytes of caller storage, in network byte order.
 * RU: Записать value в width байтов буфера вызывающего в сетевом порядке. */
static void put(unsigned char *bytes, size_t width, uint64_t value)
{
    while (width)
    {
        bytes[--width] = (unsigned char)value;
        value >>= 8;
    }
}


/* EN: Return the big-endian scalar in width borrowed bytes.
 * RU: Вернуть скаляр в сетевом порядке из width заимствованных байтов. */
static uint64_t get(const unsigned char *bytes, size_t width)
{
    uint64_t value = 0;
    for (size_t i = 0; i < width; ++i)
    {
        value = (value << 8) | bytes[i];
    }
    return value;
}


/* EN/RU: See bulk_control.h. / См. bulk_control.h. */
int styxrpc_bulk_control_write(const StyxRpcBulkRecord *record, void *output, size_t size)
{
    if (!output || size < STYXRPC_BULK_CONTROL_BYTES || !valid(record))
    {
        return 0;
    }
    unsigned char *bytes = output;
    bytes[0] = (unsigned char)record->action;
    put(bytes + 1, 8, record->id);
    put(bytes + 9, 8, record->length);
    put(bytes + 17, 4, record->transports);
    put(bytes + 21, 8, record->endpoint);
    return 1;
}


/* EN/RU: See bulk_control.h. / См. bulk_control.h. */
int styxrpc_bulk_control_read(const void *input, size_t size, StyxRpcBulkRecord *out)
{
    if (!input || !out || size != STYXRPC_BULK_CONTROL_BYTES)
    {
        return 0;
    }
    const unsigned char *bytes = input;
    StyxRpcBulkRecord record = {
        .id = get(bytes + 1, 8), .length = get(bytes + 9, 8),
        .endpoint = get(bytes + 21, 8), .transports = (uint32_t)get(bytes + 17, 4),
        .action = (StyxRpcBulkAction)bytes[0]
    };
    if (!valid(&record))
    {
        return 0;
    }
    *out = record;
    return 1;
}


/* EN/RU: See bulk_control.h. / См. bulk_control.h. */
int styxrpc_bulk_control_step(StyxRpcBulkState *state, const StyxRpcBulkRecord *record,
    int from_sender, int local, uint64_t confirmed)
{
    if (!state || !valid(record))
    {
        return 0;
    }
    if (record->action == STYXRPC_BULK_OFFER)
    {
        if (state->phase != STYXRPC_BULK_IDLE || !from_sender)
        {
            return 0;
        }
        *state = (StyxRpcBulkState){.id = record->id, .length = record->length,
            .transports = record->transports, .phase = STYXRPC_BULK_OFFERED};
        return 1;
    }
    if (record->id != state->id || state->phase < STYXRPC_BULK_OFFERED ||
        state->phase > STYXRPC_BULK_FINISHING)
    {
        return 0;
    }
    if (record->action == STYXRPC_BULK_ABORT)
    {
        state->phase = STYXRPC_BULK_ABORTED;
        return 1;
    }
    if (record->length != state->length)
    {
        return 0;
    }
    switch (record->action)
    {
    case STYXRPC_BULK_ACCEPT:
        if (from_sender || state->phase != STYXRPC_BULK_OFFERED ||
            !(record->transports & state->transports))
        {
            return 0;
        }
        state->endpoint = record->endpoint;
        state->transports = record->transports;
        state->phase = STYXRPC_BULK_ACCEPTED;
        return 1;
    case STYXRPC_BULK_FINISH:
        if (!from_sender || state->phase != STYXRPC_BULK_ACCEPTED ||
            (local && confirmed != state->length))
        {
            return 0;
        }
        state->phase = STYXRPC_BULK_FINISHING;
        return 1;
    case STYXRPC_BULK_DONE:
        if (from_sender || state->phase != STYXRPC_BULK_FINISHING ||
            (local && confirmed != state->length))
        {
            return 0;
        }
        state->phase = STYXRPC_BULK_COMPLETED;
        return 1;
    default:
        return 0;
    }
}


/* EN/RU: See bulk_control.h. / См. bulk_control.h. */
StyxRpcStatus styxrpc_bulk_message_send(StyxRpcMessagePort *port, StyxRpcBulkState *state,
    const StyxRpcBulkRecord *record, int from_sender, uint64_t confirmed)
{
    if (!state)
    {
        return STYXRPC_INVALID;
    }
    StyxRpcBulkState next = *state;
    unsigned char bytes[STYXRPC_BULK_CONTROL_BYTES];
    if (!styxrpc_bulk_control_step(&next, record, from_sender, 1, confirmed) ||
        !styxrpc_bulk_control_write(record, bytes, sizeof(bytes)))
    {
        return STYXRPC_INVALID;
    }
    StyxRpcStatus status = styxrpc_message_send(port, STYXRPC_BULK_CONTROL_TYPE,
        STYXRPC_BULK_CONTROL_VERSION, bytes, sizeof(bytes));
    if (status == STYXRPC_OK)
    {
        *state = next;
    }
    return status;
}
