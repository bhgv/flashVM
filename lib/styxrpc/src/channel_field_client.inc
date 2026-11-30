/* Copyright (c) 2026 bhgv
 * EN: Translate a typed live reference received from a channel into one field exchange.
 * RU: Выполнить обмен полем по типизированной живой ссылке, принятой из канала.
 */


/* EN: Resolve the reference using only the caller's already bound transport.
 * RU: Разрешить ссылку только в заранее привязанном транспорте вызывающего. */
static int field_route(const StyxRpcFieldTarget *target, StyxFid **module, const unsigned char **token,
    uint32_t *pid)
{
    static const unsigned char zero[STYX_CHANNEL_EXPORT_TOKEN_SIZE]; /* Unissued identity. */
    const FVM_SRecord *reference = &target->reference;
    if (!reference->payload || reference->size < STYX_CHANNEL_FIELD_ADDRESS_SIZE ||
        !memcmp(reference->payload + 1, zero, STYX_CHANNEL_FIELD_KEY_SIZE) ||
        (reference->tag != STYX_MANAGED_LIVE_REF_TAG && reference->tag != STYX_MANAGED_LIVE_GRANT_TAG &&
            reference->tag != STYX_MANAGED_RETAINED_REF_TAG))
    {
        return 0;
    }
    const unsigned char *route = reference->payload + STYX_CHANNEL_FIELD_ADDRESS_SIZE;
    size_t length = reference->size - STYX_CHANNEL_FIELD_ADDRESS_SIZE;
    if (reference->tag == STYX_MANAGED_LIVE_REF_TAG && !length)
    {
        const StyxRpcChannelRoute *parent = styxrpc_channel_lease_route(target->lease, target->route_index);
        if (!parent)
        {
            *pid = target->pid;
            return target->reverse && *pid;
        }
        *module = target->lease->module;
        *token = parent->token;
        return *module != NULL;
    }
    if (reference->tag != STYX_MANAGED_LIVE_REF_TAG && length == 4 && route[0] >= 128)
    {
        *pid = (uint32_t)route[0] << 24 | (uint32_t)route[1] << 16 | (uint32_t)route[2] << 8 | route[3];
        return target->reverse != NULL;
    }
    if (reference->tag == STYX_MANAGED_LIVE_GRANT_TAG && length == sizeof(zero) && target->lease &&
        memcmp(route, zero, sizeof(zero)))
    {
        *module = target->lease->module;
        *token = route;
        return *module != NULL;
    }
    return 0;
}


/* EN/RU: See channel_client.h. / См. channel_client.h. */
StyxRpcStatus styxrpc_channel_field_until(const StyxRpcFieldTarget *target,
    const void *replacement, size_t size, void *reply, size_t capacity, StyxRpcChannelResult *result,
    unsigned timeout_ms, StyxRpcCallStop stop, void *state)
{
    StyxFid *module = NULL;
    const unsigned char *token = NULL;
    uint32_t pid = 0;
    size_t received, used, sent;
    FVM_SRecord record;
    if (!target || target->ordinal > UINT8_MAX || !result || size > STYXRPC_MANAGED_LIMIT - 32 ||
        (target->view != 0 && target->view != 1) || (target->view && size) ||
        (target->count && (!target->array || target->ordinal || target->view || target->expected ||
            target->count > UINT32_MAX - target->index)) ||
        (replacement != NULL) != (size != 0) ||
        (target->expected != NULL) != (target->expected_size != 0) ||
        (target->expected_size && (!size || target->expected_size > STYXRPC_MANAGED_LIMIT - 32 - size ||
            fvm_srecord_read(target->expected, target->expected_size, target->expected_size, &record, &used) !=
                FVM_S_OK || used != target->expected_size)) ||
        (size && (fvm_srecord_read(replacement, size, size, &record, &used) != FVM_S_OK || used != size)) ||
        !field_route(target, &module, &token, &pid))
    {
        return STYXRPC_INVALID;
    }
    unsigned char address[STYX_CHANNEL_RANGE_ADDRESS_SIZE] = {0};
    size_t prefix = STYX_CHANNEL_FIELD_ADDRESS_SIZE;
    unsigned long tag = size ? STYX_CHANNEL_FIELD_WRITE_TAG : STYX_CHANNEL_FIELD_READ_TAG;
    address[0] = (unsigned char)target->ordinal;
    if (target->array)
    {
        const FVM_SRecord *array = target->array;
        uint32_t index = target->index;
        if (array->tag != STYXRPC_VALUE_ARRAY_VIEW || !array->payload ||
            array->size != STYX_CHANNEL_FIELD_KEY_SIZE + 4U || index == STYX_CHANNEL_FIELD_DIRECT)
        {
            return STYXRPC_INVALID;
        }
        memcpy(address + 1, array->payload, STYX_CHANNEL_FIELD_KEY_SIZE);
        address[prefix] = (unsigned char)(index >> 24);
        address[prefix + 1] = (unsigned char)(index >> 16);
        address[prefix + 2] = (unsigned char)(index >> 8);
        address[prefix + 3] = (unsigned char)index;
        prefix = STYX_CHANNEL_ELEMENT_ADDRESS_SIZE;
        tag = size ? STYX_CHANNEL_ELEMENT_WRITE_TAG : STYX_CHANNEL_ELEMENT_READ_TAG;
    }
    else
    {
        memcpy(address + 1, target->reference.payload + 1, STYX_CHANNEL_FIELD_KEY_SIZE);
    }
    if (target->view)
    {
        tag = STYX_CHANNEL_ARRAY_FIELD_TAG;
    }
    if (target->count)
    {
        uint32_t count = target->count;
        address[prefix] = (unsigned char)(count >> 24);
        address[prefix + 1] = (unsigned char)(count >> 16);
        address[prefix + 2] = (unsigned char)(count >> 8);
        address[prefix + 3] = (unsigned char)count;
        prefix = sizeof(address);
        tag = size ? STYX_CHANNEL_RANGE_WRITE_TAG : STYX_CHANNEL_RANGE_READ_TAG;
    }
    if (target->expected_size)
    {
        tag = target->array ? STYX_CHANNEL_ELEMENT_COMPARE_TAG : STYX_CHANNEL_FIELD_COMPARE_WRITE_TAG;
    }
    size_t extent = size + target->expected_size;
    unsigned char *request = malloc(extent + 32);
    if (!request)
    {
        return STYXRPC_INVALID;
    }
    unsigned char *pair = NULL;
    if (target->expected_size)
    {
        pair = malloc(extent);
        if (!pair)
        {
            free(request);
            return STYXRPC_INVALID;
        }
        memcpy(pair, target->expected, target->expected_size);
        memcpy(pair + target->expected_size, replacement, size);
        replacement = pair;
    }
    StyxRpcStatus status = fvm_srecord_write_pair(tag, address, prefix, replacement, extent,
        request, extent + 32, &sent) == FVM_S_OK ?
        styxrpc_channel_record_exchange(target->reverse, pid, module, token, request, sent, reply, capacity,
            &received, timeout_ms, stop, state) : STYXRPC_INVALID;
    free(pair);
    free(request);
    if (status != STYXRPC_OK)
    {
        return status;
    }
    if (fvm_srecord_read(reply, received, capacity, &record, &used) != FVM_S_OK || used != received ||
        record.tag != STYX_CHANNEL_FIELD_REPLY_TAG || !record.size)
    {
        return STYXRPC_INVALID;
    }
    styx_trace_ref(styxrpc_call_diagnostics_engine(), size ? "field_write" : "field_read", address + 1, NULL, target->ordinal,
        target->array ? target->index : STYX_CHANNEL_FIELD_DIRECT, target->count, record.payload[0] == 1);
    if (record.payload[0] == 255 && record.size == 1)
    {
        return STYXRPC_REMOTE_ERROR;
    }
    StyxRpcChannelResult value = {.selected = 1};
    if (target->expected_size && record.size == 1 && !record.payload[0])
    {
        value.selected = 0;
        *result = value;
        return STYXRPC_OK;
    }
    if (record.payload[0] != 1 || (size && record.size != 1))
    {
        return STYXRPC_INVALID;
    }
    if (!size)
    {
        FVM_SRecord field;
        if (fvm_srecord_read(record.payload + 1, record.size - 1, capacity, &field, &used) != FVM_S_OK ||
            used != record.size - 1 || (target->view &&
                !((field.tag == STYXRPC_VALUE_ARRAY_VIEW && field.size == STYX_CHANNEL_FIELD_KEY_SIZE + 4U) ||
                    (field.tag == STYXRPC_VALUE_NIL && !field.size))))
        {
            return STYXRPC_INVALID;
        }
        value.value = record.payload + 1;
        value.size = used;
        if (target->view && field.tag == STYXRPC_VALUE_ARRAY_VIEW)
        {
            styx_trace_ref(styxrpc_call_diagnostics_engine(), "array", field.payload, address + 1,
                target->ordinal, target->array ? target->index : STYX_CHANNEL_FIELD_DIRECT, 0, 1);
        }
    }
    *result = value;
    return STYXRPC_OK;
}
