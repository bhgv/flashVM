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
    DVM_LiveFieldResult result = dvm_live_ref_access(source, operation->live_slot, operation->live_index,
        operation->live_write,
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
        valid = valid && (source ? dvm_live_ref_managed(source, operation->live_slot, operation->live_index, 1, &frame) :
            dvm_styx_value_frame_move(&frame, field, sizeof(void *)));
    }
    else
    {
        valid = source ? dvm_live_ref_managed(source, operation->live_slot, operation->live_index, 0, &frame) :
            dvm_live_managed_snapshot(shape, field, &frame);
        valid = valid && (string ? dvm_live_string_encode(&frame, reply, capacity, size) :
            dvm_channel_value_pack(shape, &frame, channels, reply, capacity, size));
    }
    dvm_styx_value_frame_clear(&frame);
    return valid;
}


/* [GC:] EN: Root the current array and issue its stable indexing identity.
 * RU: Удержать текущий массив и выдать его стабильный ключ индексации. */
static int array_view(DVM_CallChannels *channels, DVM_LiveRef *source, void *field, const char *shape,
    const DVM_ChannelOperation *operation, void *reply, size_t capacity, size_t *size)
{
    if (shape[1] != 'a')
    {
        return 0;
    }
    DVM_StyxValueFrame frame = {0};
    int valid = source ? dvm_live_ref_array(source, operation->live_slot, operation->live_index, &frame) :
        dvm_live_managed_snapshot(shape, field, &frame);
    Array *array = H;
    if (valid)
    {
        memcpy(&array, frame.words, sizeof(array));
    }
    if (valid && array == H)
    {
        valid = fvm_srecord_write(STYX_MANAGED_NIL_TAG, NULL, 0, reply, capacity, size) == FVM_S_OK;
    }
    else if (valid)
    {
        unsigned char address[STYX_CHANNEL_FIELD_KEY_SIZE + 4];
        valid = array && (D2H(array)->t == &Tarray || dvm_live_array_is_view(array)) &&
            array->len >= 0 && (uint64_t)array->len <= INT_MAX &&
            dvm_live_fields_export(channels->live_fields, array, shape + 1, address);
        if (valid)
        {
            uint32_t length = (uint32_t)array->len;
            size_t at = STYX_CHANNEL_FIELD_KEY_SIZE;
            address[at] = length >> 24;
            address[at + 1] = length >> 16;
            address[at + 2] = length >> 8;
            address[at + 3] = length;
            valid = fvm_srecord_write(STYX_CHANNEL_ARRAY_VIEW_TAG, address, sizeof(address),
                reply, capacity, size) == FVM_S_OK;
        }
    }
    dvm_styx_value_frame_clear(&frame);
    return valid;
}


/* [GC:] EN: Derive the exact guarded address for an original field or array leaf.
 * RU: Получить точный защищённый адрес исходного поля или элемента массива. */
static void *field_address(const LiveFieldOwner *entry, const DVM_ChannelOperation *operation)
{
    if (entry->shape[0] != 'a')
    {
        return operation->live_index == STYX_CHANNEL_FIELD_DIRECT ?
            (unsigned char *)entry->object + entry->layout.frame.offset[operation->live_slot] : NULL;
    }
    Array *array = entry->object;
    uint32_t index = operation->live_index;
    size_t stride = entry->layout.frame.size;
    if (D2H(array)->t != &Tarray || !array->t || array->t == H || !array->data ||
        array->t->size != (int)stride || array->len < 0 || index >= (uint64_t)array->len)
    {
        return NULL;
    }
    return array->data + (size_t)index * stride + entry->layout.frame.offset[operation->live_slot];
}


/* [GC:] EN: Exchange a complete typed range against the original owner or its relay.
 * RU: Обменять типизированный диапазон с исходным владельцем или посредником. */
static DVM_LiveFieldResult access_range(DVM_CallChannels *channels, const LiveFieldOwner *entry,
    const DVM_ChannelOperation *operation, void *reply, size_t capacity, size_t *size)
{
    size_t length = strlen(entry->shape);
    if (entry->shape[0] != 'a' || length + 2U > STYX_SHAPE_MAX)
    {
        return DVM_LIVE_FIELD_FAILED;
    }
    char shape[STYX_SHAPE_MAX + 1] = {'('};
    memcpy(shape + 1, entry->shape, length);
    shape[length + 1U] = ')';
    Array *value = H;
    DVM_StyxValueFrame frame = {0};
    int valid;
    if (operation->live_write)
    {
        const DVM_ChannelChoice *body = &operation->choices[0];
        valid = dvm_channel_value_unpack(shape, operation->bytes + body->offset, body->size, channels, &frame) &&
            dvm_styx_value_frame_move(&frame, &value, sizeof(value)) &&
            dvm_live_array_range(entry->object, operation->live_index, operation->live_count, &value, 1);
    }
    else
    {
        valid = dvm_live_array_range(entry->object, operation->live_index, operation->live_count, &value, 0) &&
            dvm_live_managed_snapshot(shape, &value, &frame) &&
            dvm_channel_value_pack(shape, &frame, channels, reply, capacity, size);
    }
    dvm_styx_value_frame_clear(&frame);
    destroy(value);
    return valid ? DVM_LIVE_FIELD_OK : DVM_LIVE_FIELD_FAILED;
}


/* [GC:] EN: Move one field without keeping a borrowed layout across graph export.
 * RU: Перенести поле, не заимствуя раскладку на время экспорта графа. */
static DVM_LiveFieldResult access_field(DVM_CallChannels *channels, const LiveFieldOwner *entry,
    const DVM_ChannelOperation *operation, void *reply, size_t capacity, size_t *size)
{
    unsigned ordinal = operation->live_slot;
    char shape[STYX_SHAPE_MAX + 1];
    memcpy(shape, entry->layout.shape[ordinal], sizeof(shape));
    DVM_LiveRef *source = dvm_live_ref_acquire(entry->object);
    void *field = source ? NULL : field_address(entry, operation);
    DVM_ChannelOperation relayed;
    if (field && entry->shape[0] == 'a' && dvm_live_array_backed(entry->object))
    {
        uint32_t index;
        uintptr_t offset;
        source = dvm_live_array_acquire(field, &index, &offset);
        if (!source || offset != entry->layout.frame.offset[ordinal])
        {
            dvm_live_ref_release(source);
            return DVM_LIVE_FIELD_FAILED;
        }
        relayed = *operation;
        relayed.live_index = index;
        operation = &relayed;
        field = NULL;
    }
    DVM_LiveFieldResult result;
    if (!source && !field)
    {
        result = DVM_LIVE_FIELD_FAILED;
    }
    else if (operation->live_view)
    {
        result = array_view(channels, source, field, shape, operation, reply, capacity, size) ?
            DVM_LIVE_FIELD_OK : DVM_LIVE_FIELD_FAILED;
    }
    else if (*shape)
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
