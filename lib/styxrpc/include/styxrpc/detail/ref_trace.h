/* Copyright (c) 2026 bhgv
 * EN: Correlate live reference operations without emitting keys or message contents.
 * RU: Связать операции живых ссылок без вывода ключей или содержимого сообщений.
 */
#ifndef STYXRPC_REF_TRACE_H
#define STYXRPC_REF_TRACE_H

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "flashvm/srecord.h"

#define STYX_TRACE_FNV_OFFSET (((uint64_t)0xcbf29ce4UL << 32) | 0x84222325UL) /* FNV-1a initial state. */
#define STYX_TRACE_FNV_PRIME (((uint64_t)0x100UL << 32) | 0x1b3UL)          /* FNV-1a multiplier. */

/* EN: Hash issued random keys and frames containing such keys.
 * RU: Хешировать выданные случайные ключи и кадры с такими ключами. */
static uint64_t styx_trace_hash(const unsigned char *bytes, size_t size)
{
    uint64_t hash = STYX_TRACE_FNV_OFFSET;
    size_t i;
    for (i = 0; i < size; ++i)
    {
        hash = (hash ^ bytes[i]) * STYX_TRACE_FNV_PRIME;
    }
    return hash;
}


/* EN: Use the same native trace switch as the existing RPC timings.
 * RU: Использовать тот же переключатель диагностики, что и замеры RPC. */
static int styx_trace_enabled(void)
{
    const char *setting = getenv("STYXRPC_DIAGNOSTICS");
    return setting && setting[0] == '1' && !setting[1];
}


/* EN: Report one association between a capability and an operation.
 * RU: Сообщить одну связь полномочия с операцией. */
static void styx_trace_emit(const char *engine, const char *event, const unsigned char *key,
    const unsigned char *related, uint64_t frame, unsigned slot, uint32_t index, uint32_t count, unsigned result)
{
    fprintf(stderr, "NATIVESTYXRPC_REF engine=%s event=%s key=%016" PRIx64 " related=%016" PRIx64
        " frame=%016" PRIx64 " slot=%u index=%" PRIu32 " count=%" PRIu32 " result=%u\n",
        engine, event, styx_trace_hash(key, 16), related ? styx_trace_hash(related, 16) : (uint64_t)0,
        frame, slot, index, count, result);
}

#define styx_trace_ref(engine, event, key, related, slot, index, count, result) \
    do { \
        if (styx_trace_enabled()) { \
            styx_trace_emit(engine, event, key, related, 0, slot, index, count, result); \
        } \
    } while (0)

#ifdef STYXRPC_TRACE_FRAMES
#include "call_record.h"
#include "load_profile.h"

/* EN: Visit only typed records with nested values, never arbitrary byte payloads.
 * RU: Обходить только типизированные записи с вложениями, а не произвольные байты. */
static void styx_trace_nodes(const char *engine, const char *event, const FVM_SRecord *record,
    uint64_t frame, unsigned depth)
{
    size_t offset = 0;
    if ((record->tag == STYX_MANAGED_LIVE_REF_TAG || record->tag == STYX_MANAGED_LIVE_GRANT_TAG ||
        record->tag == STYX_MANAGED_RETAINED_REF_TAG) && record->size >= STYX_CHANNEL_FIELD_ADDRESS_SIZE)
    {
        styx_trace_emit(engine, event, record->payload + 1, NULL, frame, 0, 0, 0, 1);
        return;
    }
    if (depth == STYX_SHAPE_MAX || !record->size)
    {
        return;
    }
    if (record->tag == STYX_MANAGED_REF_TAG)
    {
        offset = 1;
    }
    else if (record->tag != STYX_MANAGED_GRAPH_TAG && record->tag != STYX_MANAGED_ARRAY_TAG &&
        record->tag != STYX_CALL_TUPLE_TAG)
    {
        return;
    }
    while (offset < record->size)
    {
        FVM_SRecord child;
        size_t extent;
        if (fvm_srecord_read(record->payload + offset, record->size - offset, STYX_MANAGED_LIST_LIMIT,
                &child, &extent) != FVM_S_OK)
        {
            return;
        }
        styx_trace_nodes(engine, event, &child, frame, depth + 1);
        offset += extent;
    }
}


/* EN: Link exactly the frame carried by an accepted send or receive.
 * RU: Привязать точный кадр принятой отправки или подтверждённого приёма. */
static void styx_trace_frame(const char *engine, const char *event, const void *bytes, size_t size)
{
    if (styx_trace_enabled() && bytes && size)
    {
        FVM_SRecord record;
        size_t used;
        if (fvm_srecord_read(bytes, size, STYX_MANAGED_LIST_LIMIT, &record, &used) == FVM_S_OK &&
            used == size && record.tag == STYX_MANAGED_GRAPH_TAG)
        {
            styx_trace_nodes(engine, event, &record, styx_trace_hash(bytes, size), 0);
        }
    }
}
#endif

#endif
