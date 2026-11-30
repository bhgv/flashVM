/* Copyright (c) 2026 bhgv
 * EN: Admit complete typed operations before accessing a native mailbox.
 * RU: Допустить полные типизированные операции до обращения к нативному ящику.
 */


/* EN: Admit a nested capability only if this bus already issued its exact key and type.
 * RU: Допустить вложенное полномочие только после выдачи точного ключа и типа этой шиной. */
static int admit_nested(const void *context, const char *type, uint32_t key)
{
    const DVM_ChannelBus *bus = context;
    const char *end = styxshape_end(type);
    size_t size = (size_t)(end - type) - 3;
    for (size_t i = 0; i < bus->count; i++)
    {
        if (bus->schemas[i].key == key)
        {
            const char *shape = bus->schemas[i].shape;
            return strlen(shape) == size + 2 && !memcmp(shape + 1, type + 2, size);
        }
    }
    return 0;
}


/* EN: Parse one direction and check its key against immutable call keys.
 * RU: Разобрать одно направление и проверить его ключ по ключам вызова. */
static int parse_choice(const DVM_ChannelBus *bus, const FVM_SRecord *record,
    DVM_ChannelOperation *request)
{
    if (record->size < 4 ||
        (record->tag != DVM_CHANNEL_BUS_SEND && record->tag != DVM_CHANNEL_BUS_RECV))
    {
        return 0;
    }
    const unsigned char *id = record->payload;
    const uint32_t key = (uint32_t)id[0] << 24 | (uint32_t)id[1] << 16 |
        (uint32_t)id[2] << 8 | id[3];
    unsigned slot = 0;
    while (slot < bus->count && bus->schemas[slot].key != key)
    {
        slot++;
    }
    if (slot == bus->count)
    {
        return 0;
    }
    const char *shape = bus->schemas[slot].shape;
    int typed = strcmp(shape, "(i)") != 0;
    int recv = record->tag == DVM_CHANNEL_BUS_RECV;
    size_t size = record->size - 4;
    int64_t integer = 0;
    if (recv)
    {
        if (size)
        {
            return 0;
        }
    }
    else if (typed)
    {
        FVM_SRecord value;
        size_t used;
        if (fvm_srecord_read(id + 4, size, STYX_MANAGED_LIST_LIMIT, &value, &used) != FVM_S_OK ||
            used != size || !styxmanaged_channel_value(shape, &value, admit_nested, bus, bus->grants))
        {
            return 0;
        }
    }
    else
    {
        StyxScalarKind kind;
        if (!styxscalarread(STYX_CALL_INT_TAG, id + 4, size, &kind, &integer) ||
            kind != STYX_SCALAR_VALUE || integer < INT32_MIN || integer > INT32_MAX)
        {
            return 0;
        }
    }
    request->typed |= typed;
    request->choices[request->count++] = (DVM_ChannelChoice){.slot = slot, .recv = recv,
        .offset = (size_t)(id + 4 - request->bytes), .size = size, .integer = (int32_t)integer};
    return 1;
}


/* EN: Parse one complete operation, including every guard before admission.
 * RU: Разобрать полную операцию и проверить все её ветки до приёма. */
static FVM_SResult parse_request(const DVM_ChannelBus *bus, size_t size, DVM_ChannelOperation *request)
{
    FVM_SRecord record;
    size_t used;
    FVM_SResult decoded = fvm_srecord_read(request->bytes, size, DVM_CHANNEL_BUS_WIRE, &record, &used);
    if (decoded != FVM_S_OK)
    {
        return decoded;
    }
    if (used != size)
    {
        return FVM_S_INVALID;
    }
    request->extent = size;
    int range = record.tag == STYX_CHANNEL_RANGE_READ_TAG || record.tag == STYX_CHANNEL_RANGE_WRITE_TAG;
    if (range || record.tag == STYX_CHANNEL_ARRAY_FIELD_TAG ||
        (record.tag >= STYX_CHANNEL_FIELD_READ_TAG && record.tag <= STYX_CHANNEL_FIELD_COMPARE_WRITE_TAG) ||
        (record.tag >= STYX_CHANNEL_ELEMENT_READ_TAG && record.tag <= STYX_CHANNEL_ELEMENT_COMPARE_TAG))
    {
        int view = record.tag == STYX_CHANNEL_ARRAY_FIELD_TAG;
        int indexed = (view && record.size == STYX_CHANNEL_ELEMENT_ADDRESS_SIZE) ||
            range || record.tag >= STYX_CHANNEL_ELEMENT_READ_TAG;
        int write = !view && record.tag != STYX_CHANNEL_FIELD_READ_TAG && record.tag != STYX_CHANNEL_ELEMENT_READ_TAG &&
            record.tag != STYX_CHANNEL_RANGE_READ_TAG;
        const unsigned char *address = record.payload;
        size_t prefix = range ? STYX_CHANNEL_RANGE_ADDRESS_SIZE :
            indexed ? STYX_CHANNEL_ELEMENT_ADDRESS_SIZE : STYX_CHANNEL_FIELD_ADDRESS_SIZE;
        if (!bus->live_fields || record.size < prefix || (record.size > prefix) != write)
        {
            return FVM_S_INVALID;
        }
        request->live_field = 1;
        request->live_slot = address[0];
        memcpy(request->live_key, address + 1, sizeof(request->live_key));
        request->live_index = STYX_CHANNEL_FIELD_DIRECT;
        if (indexed)
        {
            const unsigned char *index = address + STYX_CHANNEL_FIELD_ADDRESS_SIZE;
            request->live_index = (uint32_t)index[0] << 24 | (uint32_t)index[1] << 16 |
                (uint32_t)index[2] << 8 | index[3];
            if (request->live_index == STYX_CHANNEL_FIELD_DIRECT)
            {
                return FVM_S_INVALID;
            }
        }
        if (range)
        {
            const unsigned char *n = address + STYX_CHANNEL_ELEMENT_ADDRESS_SIZE;
            request->live_count = (uint32_t)n[0] << 24 | (uint32_t)n[1] << 16 | (uint32_t)n[2] << 8 | n[3];
            if (request->live_slot || !request->live_count ||
                request->live_count > UINT32_MAX - request->live_index)
            {
                return FVM_S_INVALID;
            }
        }
        request->live_view = view;
        request->live_write = write;
        request->live_compare = record.tag == STYX_CHANNEL_FIELD_COMPARE_WRITE_TAG ||
            record.tag == STYX_CHANNEL_ELEMENT_COMPARE_TAG;
        request->typed = 1;
        request->choices[0].offset = (size_t)(address - request->bytes) + prefix;
        request->choices[0].size = record.size - prefix;
        return FVM_S_OK;
    }
    if (record.tag != DVM_CHANNEL_BUS_ALT && record.tag != DVM_CHANNEL_BUS_TRY_ALT &&
        record.tag != DVM_CHANNEL_BUS_WAIT_ALT)
    {
        return parse_choice(bus, &record, request) ? FVM_S_OK : FVM_S_INVALID;
    }
    request->alt = 1;
    request->immediate = record.tag == DVM_CHANNEL_BUS_TRY_ALT;
    if (record.tag == DVM_CHANNEL_BUS_WAIT_ALT)
    {
        uint64_t now;
        if (!dvm_host_clock_ms(&now) || now > UINT64_MAX - CHANNEL_ALT_WINDOW_MS)
        {
            return FVM_S_INVALID;
        }
        request->deadline = now + CHANNEL_ALT_WINDOW_MS;
    }
    const unsigned char *cursor = record.payload;
    size_t remaining = record.size;
    while (remaining)
    {
        if (request->count == DVM_CHANNEL_BUS_SLOTS ||
            fvm_srecord_read(cursor, remaining, DVM_CHANNEL_BUS_WIRE, &record, &used) != FVM_S_OK ||
            !parse_choice(bus, &record, request))
        {
            return FVM_S_INVALID;
        }
        cursor += used;
        remaining -= used;
    }
    return request->count ? FVM_S_OK : FVM_S_INVALID;
}
