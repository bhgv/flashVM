/* Copyright (c) 2026 bhgv
 * [GC:] EN: Resolve an array alias to exact remote elements.
 * RU: Разрешить алиас массива до точных удалённых элементов.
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
        !field_exchange(reference, slot, index, 0, STYX_CHANNEL_ARRAY_FIELD_TAG, NULL, 0, reply, sizeof(reply), &response) ||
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
    styx_trace_ref("disvm", "array", view.payload, reference->key, slot, index, candidate.length, 1);
    return dvm_channel_value_root(frame);
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_array_backed(const Array *array)
{
    return array && array != H && (dvm_live_array_is_view(array) ||
        (D2H(array)->t == &Tarray && dvm_live_array_is_view(array->root)));
}

typedef struct ArraySnapshot
{
    DVM_LiveRef *binding; /* Borrowed native pin until the copy completes. */
    Array *source; /* Borrowed checked array or slice under the caller's root. */
    Array *result; /* Owned local copy after allocation, until publication. */
    uint32_t first; /* Source index of the first element in this view. */
    int rooted; /* Temporary GC root for result across remote reads. */
    DVM_StyxValueFrame staged; /* One managed member held until publication. */
} ArraySnapshot;


/* [GC:] EN: Fetch each typed element with the exact array key and fill owned storage.
 * RU: Получить каждый типизированный элемент по точному ключу и заполнить свою память. */
static int copy_live_array(void *state)
{
    ArraySnapshot *copy = state;
    const DVM_LiveFieldLayout *layout = &copy->binding->layout;
    copy->result = H2D(Array *, heaparray(copy->source->t, copy->source->len));
    if (!dvm_runtime_root_add(D2H(copy->result)))
    {
        return 0;
    }
    copy->rooted = 1;
    Setmark(D2H(copy->result));
    for (uint32_t i = 0; i < (uint32_t)copy->source->len; ++i)
    {
        unsigned char *element = copy->result->data + i * layout->frame.size;
        for (size_t slot = 0; slot < layout->frame.count; ++slot)
        {
            void *address = element + layout->frame.offset[slot];
            uint32_t index = copy->first + i;
            if (layout->shape[slot][0])
            {
                if (!dvm_live_ref_managed(copy->binding, slot, index, 0, &copy->staged) ||
                    !dvm_styx_value_frame_move(&copy->staged, address, sizeof(void *)))
                {
                    return 0;
                }
                dvm_styx_value_frame_clear(&copy->staged);
            }
            else
            {
                uint64_t scalar;
                if (dvm_live_ref_access(copy->binding, slot, index, 0, &scalar, NULL) != DVM_LIVE_FIELD_OK)
                {
                    return 0;
                }
                memcpy(address, &scalar, layout->frame.width[slot]);
            }
        }
    }
    return 1;
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
Array *dvm_live_array_snapshot(Array *array)
{
    if (!dvm_live_array_backed(array))
    {
        return NULL;
    }
    Array *snapshot;
    if (dvm_live_array_range(array, 0, (size_t)array->len, &snapshot, 0))
    {
        return snapshot;
    }
    Array *root = dvm_live_array_is_view(array) ? array : array->root;
    DVM_LiveRef *binding = dvm_live_ref_acquire(root);
    if (!binding)
    {
        return NULL;
    }
    size_t width = binding->layout.frame.size;
    uintptr_t start = (uintptr_t)array->data - (uintptr_t)root->data;
    ArraySnapshot copy = {.binding = binding, .source = array};
    int valid = width && start % width == 0 && start / width <= binding->length &&
        array->len >= 0 && (size_t)array->len <= binding->length - start / width;
    if (valid)
    {
        copy.first = (uint32_t)(start / width);
        valid = kprotect(copy_live_array, &copy);
    }
    dvm_styx_value_frame_clear(&copy.staged);
    if (copy.rooted)
    {
        dvm_runtime_root_remove(D2H(copy.result));
    }
    dvm_live_ref_release(binding);
    if (!valid)
    {
        if (copy.result)
        {
            destroy(copy.result);
        }
        return NULL;
    }
    return copy.result;
}
