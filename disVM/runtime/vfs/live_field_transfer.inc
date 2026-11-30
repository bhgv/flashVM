/* Copyright (c) 2026 bhgv
 * [GC:] EN: Transfer exact managed fields and relay operations to their original owner.
 * RU: Передавать типизированные поля и направлять операции исходному владельцу.
 */


/* EN: Forward a scalar operation, preserving the original owner's compare result.
 * RU: Перенаправить скалярную операцию, сохранив результат сравнения у владельца. */
static DVM_LiveFieldResult relay_scalar(DVM_LiveRef *source, char kind,
    const DVM_ChannelOperation *operation, void *reply, size_t capacity, size_t *size)
{
    uint64_t scalar = 0, expected = 0;
    if (operation->live_write && !decode_write(kind, operation, &expected, &scalar))
    {
        return DVM_LIVE_FIELD_FAILED;
    }
    DVM_LiveFieldResult result = dvm_live_ref_access(source, operation->live_slot, operation->live_write,
        &scalar, operation->live_compare ? &expected : NULL);
    if (result == DVM_LIVE_FIELD_OK && !operation->live_write &&
        !dvm_live_field_encode(kind, &scalar, reply, capacity, size))
    {
        return DVM_LIVE_FIELD_FAILED;
    }
    return result;
}


/* [GC:] EN: Move a rooted pointer slot or relay it in the new owner's wire context.
 * RU: Перенести указатель под корнем либо передать его в контексте нового владельца. */
static int transfer_managed(DVM_CallChannels *channels, DVM_LiveRef *source, void *field,
    const char *shape, const DVM_ChannelOperation *operation, void *reply, size_t capacity, size_t *size)
{
    DVM_StyxValueFrame frame = {0};
    int string = shape[1] == 's';
    int valid;
    if (operation->live_write)
    {
        const DVM_ChannelChoice *value = &operation->choices[0];
        const unsigned char *bytes = operation->bytes + value->offset;
        valid = !operation->live_compare && (string ? dvm_live_string_decode(bytes, value->size, &frame) :
            dvm_channel_value_unpack(shape, bytes, value->size, channels, &frame));
        valid = valid && (source ? dvm_live_ref_managed(source, operation->live_slot, 1, &frame) :
            dvm_styx_value_frame_move(&frame, field, sizeof(void *)));
    }
    else
    {
        valid = source ? dvm_live_ref_managed(source, operation->live_slot, 0, &frame) :
            dvm_live_managed_snapshot(shape, field, &frame);
        valid = valid && (string ? dvm_live_string_encode(&frame, reply, capacity, size) :
            dvm_channel_value_pack(shape, &frame, channels, reply, capacity, size));
    }
    dvm_styx_value_frame_clear(&frame);
    return valid;
}


/* [GC:] EN: Move one field without keeping a borrowed layout across graph export.
 * RU: Перенести поле, не заимствуя раскладку на время экспорта графа. */
static DVM_LiveFieldResult access_field(DVM_CallChannels *channels, const LiveFieldOwner *entry,
    const DVM_ChannelOperation *operation, void *reply, size_t capacity, size_t *size)
{
    unsigned ordinal = operation->live_slot;
    unsigned char *field = (unsigned char *)entry->object + entry->layout.frame.offset[ordinal];
    char shape[STYX_SHAPE_MAX + 1];
    memcpy(shape, entry->layout.shape[ordinal], sizeof(shape));
    DVM_LiveRef *source = dvm_live_ref_acquire(entry->object);
    DVM_LiveFieldResult result;
    if (*shape)
    {
        result = transfer_managed(channels, source, field, shape, operation, reply, capacity, size) ?
            DVM_LIVE_FIELD_OK : DVM_LIVE_FIELD_FAILED;
    }
    else
    {
        result = source ? relay_scalar(source, entry->layout.kind[ordinal], operation, reply, capacity, size) :
            access_scalar(entry, operation, field, reply, size);
    }
    dvm_live_ref_release(source);
    return result;
}
