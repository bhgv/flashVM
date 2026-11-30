/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve a compiler-owned array indexing view to exact remote elements.
 * RU: Разрешить представление индексации компилятора до точных удалённых элементов.
 */


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
DVM_LiveRef *dvm_live_array_acquire(const void *address, uint32_t *index, uintptr_t *offset)
{
    DVM_LiveRef *found = NULL;
    pthread_mutex_lock(&live_lock);
    for (DVM_LiveRef *entry = proxies; entry; entry = entry->next)
    {
        if (entry->shape[0] != 'a')
        {
            continue;
        }
        uintptr_t start = (uintptr_t)((Array *)entry->object)->data;
        size_t width = entry->layout.frame.size;
        if ((uintptr_t)address >= start && (uintptr_t)address - start < width * entry->length &&
            __atomic_load_n(&entry->pins, __ATOMIC_RELAXED) < UINT_MAX)
        {
            size_t displacement = (uintptr_t)address - start;
            *index = (uint32_t)(displacement / width);
            *offset = displacement % width;
            __atomic_add_fetch(&entry->pins, 1, __ATOMIC_RELAXED);
            found = entry;
            break;
        }
    }
    pthread_mutex_unlock(&live_lock);
    return found;
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_ref_array(DVM_LiveRef *reference, unsigned slot, uint32_t index, DVM_StyxValueFrame *frame)
{
    unsigned char reply[DVM_LIVE_FIELD_RECORD_CAPACITY];
    FVM_SRecord response, view;
    size_t used;
    if (slot >= reference->layout.frame.count || reference->layout.kind[slot] != 'a' ||
        !field_exchange(reference, slot, index, STYX_CHANNEL_ARRAY_FIELD_TAG, NULL, 0, reply, sizeof(reply), &response) ||
        response.payload[0] != 1 ||
        fvm_srecord_read(response.payload + 1, response.size - 1, sizeof(reply), &view, &used) != FVM_S_OK ||
        used != response.size - 1 || !dvm_channel_value_empty(reference->layout.shape[slot], frame))
    {
        return 0;
    }
    if (view.tag == STYX_MANAGED_NIL_TAG && !view.size)
    {
        return 1;
    }
    if (view.tag != STYX_CHANNEL_ARRAY_VIEW_TAG || view.size != STYX_CHANNEL_FIELD_KEY_SIZE + 4)
    {
        return 0;
    }
    const unsigned char *length = view.payload + STYX_CHANNEL_FIELD_KEY_SIZE;
    DVM_LiveRef candidate = {.peer = reference->peer, .scope = field_scope(reference), .lease = reference->lease,
        .has_token = reference->has_token, .length = (uint32_t)length[0] << 24 | (uint32_t)length[1] << 16 |
            (uint32_t)length[2] << 8 | length[3]};
    memcpy(candidate.token, reference->token, sizeof(candidate.token));
    void *array = decode_proxy(reference->layout.shape[slot] + 1, view.payload, &candidate);
    if (!array)
    {
        return 0;
    }
    memcpy(frame->words, &array, sizeof(array));
    return dvm_channel_value_root(frame);
}
