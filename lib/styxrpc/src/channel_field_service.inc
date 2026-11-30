/* Copyright (c) 2026 bhgv
 * EN: Decode one UniBus field operation and frame its confirmed result.
 * RU: Разобрать одну операцию поля UniBus и оформить подтверждённый результат.
 */
#include "styxrpc/channel_ref.h"
#include "styxrpc/detail/ref_trace.h"
#include "call_record.h"

/* EN: Parse the exact address and zero, one or two checked value records.
 * RU: Разобрать точный адрес и ноль, одну или две проверенные записи значений. */
static int ref_request(const FVM_SRecord *record, StyxRpcFieldRequest *field)
{
    unsigned long tag = record->tag;
    int view = tag == STYX_CHANNEL_ARRAY_FIELD_TAG;
    int direct = tag >= STYX_CHANNEL_FIELD_READ_TAG && tag <= STYX_CHANNEL_FIELD_COMPARE_WRITE_TAG;
    int element = tag >= STYX_CHANNEL_ELEMENT_READ_TAG && tag <= STYX_CHANNEL_ELEMENT_COMPARE_TAG;
    int range = tag == STYX_CHANNEL_RANGE_READ_TAG || tag == STYX_CHANNEL_RANGE_WRITE_TAG;
    if (!view && !direct && !element && !range)
    {
        return 0;
    }
    field->view = view;
    field->indexed = range || element || (view && record->size == STYX_CHANNEL_ELEMENT_ADDRESS_SIZE);
    size_t prefix = field->indexed ? STYX_CHANNEL_ELEMENT_ADDRESS_SIZE : STYX_CHANNEL_FIELD_ADDRESS_SIZE;
    if (range)
    {
        prefix = STYX_CHANNEL_RANGE_ADDRESS_SIZE;
    }
    if (record->size < prefix)
    {
        return 0;
    }
    field->ordinal = record->payload[0];
    field->key = record->payload + 1;
    if (field->indexed)
    {
        const unsigned char *i = record->payload + STYX_CHANNEL_FIELD_ADDRESS_SIZE;
        field->index = (uint32_t)i[0] << 24 | (uint32_t)i[1] << 16 | (uint32_t)i[2] << 8 | i[3];
        if (field->index == STYX_CHANNEL_FIELD_DIRECT)
        {
            return 0;
        }
    }
    if (range)
    {
        const unsigned char *n = record->payload + STYX_CHANNEL_ELEMENT_ADDRESS_SIZE;
        field->count = (uint32_t)n[0] << 24 | (uint32_t)n[1] << 16 | (uint32_t)n[2] << 8 | n[3];
        if (field->ordinal || !field->count || field->count > UINT32_MAX - field->index)
        {
            return 0;
        }
    }
    int write = !view && tag != STYX_CHANNEL_FIELD_READ_TAG && tag != STYX_CHANNEL_ELEMENT_READ_TAG &&
        tag != STYX_CHANNEL_RANGE_READ_TAG;
    if (!write)
    {
        return record->size == prefix;
    }
    FVM_SRecord value;
    if (tag == STYX_CHANNEL_FIELD_COMPARE_WRITE_TAG || tag == STYX_CHANNEL_ELEMENT_COMPARE_TAG)
    {
        field->expected = record->payload + prefix;
        if (fvm_srecord_read(field->expected, record->size - prefix, STYXRPC_MANAGED_LIMIT,
                &value, &field->expected_size) != FVM_S_OK)
        {
            return 0;
        }
        prefix += field->expected_size;
    }
    field->value = record->payload + prefix;
    field->size = record->size - prefix;
    size_t used;
    return fvm_srecord_read(field->value, field->size, STYXRPC_MANAGED_LIMIT, &value, &used) == FVM_S_OK &&
        used == field->size;
}



/* EN: Run the borrowed callback after validation and write the cached response.
 * reply has two STYXRPC_MANAGED_LIMIT regions. Return 1 for a complete result.
 * RU: Вызвать заимствованный колбэк после проверки и записать ответ в два
 * участка STYXRPC_MANAGED_LIMIT. Вернуть 1 для полного ответа. */
static int ref_reply(const StyxRpcChannelRef *owner, const StyxRpcFieldRequest *field,
    unsigned char *reply, size_t *size)
{
    FVM_SRecord record;
    size_t used;
    unsigned char *value = reply + STYXRPC_MANAGED_LIMIT;
    size_t capacity = STYXRPC_MANAGED_LIMIT - 32U;
    size_t extent = 0;
    StyxRpcStatus status = owner->access(owner->context, field, value, capacity, &extent);
    unsigned char result = 255;
    if (status == STYXRPC_OK && extent <= capacity && (field->value ? !extent :
            fvm_srecord_read(value, extent, capacity, &record, &used) == FVM_S_OK && used == extent))
    {
        result = 1;
    }
    else
    {
        result = status == STYXRPC_MORE && field->expected ? 0 : 255;
        extent = 0;
    }
    if (fvm_srecord_write_pair(STYX_CHANNEL_FIELD_REPLY_TAG, &result, 1, value, extent,
            reply, STYXRPC_MANAGED_LIMIT, size) != FVM_S_OK)
    {
        return 0;
    }
    styx_trace_ref("sdk", field->value ? "owner_write" : "owner_read", field->key, NULL,
        field->ordinal, field->indexed ? field->index : STYX_CHANNEL_FIELD_DIRECT, field->count, result == 1);
    return 1;
}
