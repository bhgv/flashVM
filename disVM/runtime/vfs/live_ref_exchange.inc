/* Copyright (c) 2026 bhgv
 * EN: Exchange exact scalar and managed field operations on a live binding.
 * RU: Обменивать точные операции скалярных и управляемых полей живой привязки.
 */


/* EN: Transfer one request and keep the returned frame in caller storage.
 * RU: Передать один запрос и оставить кадр ответа в буфере вызывающего. */
static int field_exchange(DVM_LiveRef *reference, unsigned slot, uint32_t index, uint32_t count, unsigned long tag,
    const void *value, size_t size, void *reply, size_t capacity, FVM_SRecord *record)
{
    if (slot >= reference->layout.frame.count || dvm_cancel_requested(field_scope(reference)) ||
        size > DVM_CHANNEL_BUS_WIRE - 32 ||
        ((index != STYX_CHANNEL_FIELD_DIRECT) != (reference->shape[0] == 'a')) ||
        (index != STYX_CHANNEL_FIELD_DIRECT && (index >= reference->length || count > reference->length - index)))
    {
        return 0;
    }
    unsigned char address[STYX_CHANNEL_RANGE_ADDRESS_SIZE] = {slot};
    memcpy(address + 1, reference->key, sizeof(reference->key));
    size_t prefix = STYX_CHANNEL_FIELD_ADDRESS_SIZE;
    if (index != STYX_CHANNEL_FIELD_DIRECT)
    {
        address[prefix] = index >> 24;
        address[prefix + 1] = index >> 16;
        address[prefix + 2] = index >> 8;
        address[prefix + 3] = index;
        prefix = STYX_CHANNEL_ELEMENT_ADDRESS_SIZE;
        if (count)
        {
            address[prefix] = count >> 24;
            address[prefix + 1] = count >> 16;
            address[prefix + 2] = count >> 8;
            address[prefix + 3] = count;
            prefix = sizeof(address);
            tag = size ? STYX_CHANNEL_RANGE_WRITE_TAG : STYX_CHANNEL_RANGE_READ_TAG;
        }
        else if (tag != STYX_CHANNEL_ARRAY_FIELD_TAG)
        {
            tag = STYX_CHANNEL_ELEMENT_READ_TAG + (tag - STYX_CHANNEL_FIELD_READ_TAG);
        }
    }
    unsigned char small[DVM_LIVE_FIELD_RECORD_CAPACITY];
    size_t request_capacity = size + 32;
    unsigned char *request = request_capacity > sizeof(small) ? malloc(request_capacity) : small;
    size_t sent, received, extent;
    int valid = request && fvm_srecord_write_pair(tag, address, prefix, value, size,
            request, request_capacity, &sent) == FVM_S_OK &&
        dvm_live_fields_exchange(reference->peer, field_scope(reference), reference->has_token ? reference->token : NULL,
            request, sent, reply, capacity, &received) &&
        fvm_srecord_read(reply, received, capacity, record, &extent) == FVM_S_OK &&
        extent == received && record->tag == DVM_CHANNEL_BUS_TYPED_REPLY && record->size;
    if (request != small)
    {
        free(request);
    }
    styx_trace_ref("disvm", size ? "field_write" : "field_read", reference->key, NULL,
        slot, index, count, valid && record->payload[0] == 1);
    return valid;
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
DVM_LiveFieldResult dvm_live_ref_access(DVM_LiveRef *reference, unsigned slot, uint32_t index, int write,
    void *scalar, const void *expected)
{
    if (slot >= reference->layout.frame.count || dvm_cancel_requested(field_scope(reference)))
    {
        return DVM_LIVE_FIELD_FAILED;
    }
    const char kind = reference->layout.kind[slot];
    unsigned char value[2U * STYX_SCALAR_RECORD_CAPACITY];
    unsigned char reply[DVM_LIVE_FIELD_RECORD_CAPACITY];
    size_t size = 0;
    FVM_SRecord record;
    unsigned long tag = write ? STYX_CHANNEL_FIELD_WRITE_TAG : STYX_CHANNEL_FIELD_READ_TAG;
    if (write)
    {
        size_t replacement;
        if ((expected && !dvm_live_field_encode(kind, expected, value, sizeof(value), &size)) ||
            !dvm_live_field_encode(kind, scalar, value + size, sizeof(value) - size, &replacement))
        {
            return DVM_LIVE_FIELD_FAILED;
        }
        tag = expected ? STYX_CHANNEL_FIELD_COMPARE_WRITE_TAG : STYX_CHANNEL_FIELD_WRITE_TAG;
        size += replacement;
    }
    if (!field_exchange(reference, slot, index, 0, tag, value, size, reply, sizeof(reply), &record))
    {
        return DVM_LIVE_FIELD_FAILED;
    }
    if (expected && record.size == 1 && !record.payload[0])
    {
        return DVM_LIVE_FIELD_CONFLICT;
    }
    return record.payload[0] == 1 && (write ? record.size == 1 :
        dvm_live_field_decode(kind, record.payload + 1, record.size - 1, scalar)) ?
        DVM_LIVE_FIELD_OK : DVM_LIVE_FIELD_FAILED;
}


/* EN: Keep the bounded string representation used by scalar ADTs.
 * RU: Сохранить ограниченное представление строк скалярных ADT. */
static int field_string(DVM_LiveRef *reference, unsigned slot, uint32_t index, int write, DVM_StyxValueFrame *frame)
{
    unsigned char value[STYX_LIVE_STRING_FRAME], reply[DVM_LIVE_FIELD_RECORD_CAPACITY];
    size_t size = 0;
    FVM_SRecord record;
    unsigned long tag = write ? STYX_CHANNEL_FIELD_WRITE_TAG : STYX_CHANNEL_FIELD_READ_TAG;
    return (!write || dvm_live_string_encode(frame, value, sizeof(value), &size)) &&
        field_exchange(reference, slot, index, 0, tag, value, size, reply, sizeof(reply), &record) &&
        record.payload[0] == 1 &&
        (write ? record.size == 1 : dvm_live_string_decode(record.payload + 1, record.size - 1, frame));
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_ref_managed(DVM_LiveRef *reference, unsigned slot, uint32_t index, int write, DVM_StyxValueFrame *frame)
{
    if (slot >= reference->layout.frame.count || !reference->layout.shape[slot][0])
    {
        return 0;
    }
    if (reference->layout.kind[slot] == 's')
    {
        return field_string(reference, slot, index, write, frame);
    }
    const char *shape = reference->layout.shape[slot];
    DVM_CallChannels channels = {.persistent = reference->lease, .message = field_scope(reference),
        .live_peer = reference->peer, .live_token = reference->has_token ? reference->token : NULL};
    size_t capacity = DVM_CHANNEL_BUS_WIRE - 32;
    unsigned char *bytes = malloc(DVM_CHANNEL_BUS_WIRE);
    size_t size = 0;
    FVM_SRecord record;
    unsigned long tag = write ? STYX_CHANNEL_FIELD_WRITE_TAG : STYX_CHANNEL_FIELD_READ_TAG;
    int valid = bytes && (!write || dvm_channel_value_pack(shape, frame, &channels, bytes, capacity, &size)) &&
        field_exchange(reference, slot, index, 0, tag, bytes, size, bytes, DVM_CHANNEL_BUS_WIRE, &record) &&
        record.payload[0] == 1 && (write ? record.size == 1 :
            dvm_channel_value_unpack(shape, record.payload + 1, record.size - 1, &channels, frame));
    free(bytes);
    return valid;
}
