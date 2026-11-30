/* Copyright (c) 2026 bhgv
 * [GC:] EN: Move a checked array span as one typed graph frame.
 * RU: Передавать проверенный диапазон массива одним типизированным кадром.
 */

typedef struct ArrayRange
{
    Array *array;                 /* Borrowed array through the caller or field owner. */
    Array *value;                 /* Borrowed input or owned result after snapshot. */
    size_t first;                 /* Validated zero-based offset into array. */
    size_t count;                 /* Exact number of elements. */
    int write;                    /* Replace the span when set. */
    unsigned char *bytes;         /* Owned staging through the guarded call. */
    DVM_LiveRef *binding;         /* Owned when operating on remote backing. */
    int pinned;                   /* Holds value across allocation and mapped waits. */
    DVM_StyxValueFrame frame;     /* Rooted temporary graph frame. */
} ArrayRange;


/* EN: Check the mapped layout of a concrete array against the destination type.
 * RU: Проверить раскладку обычного массива по типу назначения. */
static int range_value(const ArrayRange *range)
{
    Array *value = range->value;
    Type *type = range->array->t;
    return value && value != H && D2H(value)->t == &Tarray && !dvm_live_array_backed(value) &&
        value->t && value->t != H && value->len == (WORD)range->count &&
        value->t->size == type->size && value->t->np == type->np &&
        (!type->np || !memcmp(value->t->map, type->map, type->np));
}


/* [GC:] EN: Copy staged, disjoint array storage under the runtime's owner guard.
 * RU: Копировать непересекающееся хранилище под охраной владельца VM. */
static void copy_range(const void *source, void *destination, Type *type, size_t count)
{
    if (dvm_runtime_guarded_copies)
    {
        dvm_runtime_mapped_array_span(source, destination, type, count);
        return;
    }
    const uchar *from = source;
    uchar *to = destination;
    for (size_t i = 0; type->np && i < count; ++i)
    {
        incmem((void *)(from + i * type->size), type);
        freeptrs(to + i * type->size, type);
    }
    memmove(to, from, count * (size_t)type->size);
}


/* [GC:] EN: Read or commit one local span under the mapped-copy guard.
 * RU: Прочитать или заменить локальный диапазон под охраной копирования. */
static int local_range(ArrayRange *range)
{
    Type *type = range->array->t;
    void *at = range->array->data + range->first * (size_t)type->size;
    if (!range->write)
    {
        range->value = H2D(Array *, heaparray(type, range->count));
        range->pinned = dvm_runtime_root_add(D2H(range->value));
        if (!range->pinned)
        {
            return 0;
        }
        Setmark(D2H(range->value));
        copy_range(at, range->value->data, type, range->count);
    }
    else
    {
        copy_range(range->value->data, at, type, range->count);
    }
    return 1;
}


/* [GC:] EN: Encode and exchange a range on the exact backing grant.
 * RU: Закодировать и обменять диапазон через точную выдачу исходного массива. */
static int remote_range(ArrayRange *range)
{
    Array *array = range->array;
    Array *root = dvm_live_array_is_view(array) ? array : array->root;
    if ((uintptr_t)array->data < (uintptr_t)root->data)
    {
        return 0;
    }
    size_t displacement = (uintptr_t)array->data - (uintptr_t)root->data;
    size_t width = (size_t)array->t->size;
    DVM_LiveRef *binding = dvm_live_ref_acquire(root);
    range->binding = binding;
    size_t first = displacement / width + range->first;
    if (!binding || displacement % width || first > binding->length || range->count > binding->length - first)
    {
        return 0;
    }

    char shape[STYX_SHAPE_MAX + 1];
    size_t length = strlen(binding->shape);
    if (length + 2U > STYX_SHAPE_MAX)
    {
        return 0;
    }
    shape[0] = '(';
    memcpy(shape + 1, binding->shape, length);
    shape[length + 1] = ')';
    shape[length + 2] = 0;
    DVM_CallChannels channels = {.persistent = binding->lease, .message = field_scope(binding),
        .live_peer = binding->peer, .live_token = binding->has_token ? binding->token : NULL};
    FVM_SRecord response;
    size_t size = 0;
    range->bytes = malloc(DVM_CHANNEL_BUS_WIRE);
    if (!range->bytes || (range->write &&
        (!dvm_live_managed_snapshot(shape, &range->value, &range->frame) ||
         !dvm_channel_value_pack(shape, &range->frame, &channels, range->bytes, DVM_CHANNEL_BUS_WIRE - 32, &size))))
    {
        return 0;
    }
    if (!field_exchange(binding, 0, (uint32_t)first, (uint32_t)range->count, STYX_CHANNEL_FIELD_READ_TAG,
            range->bytes, size, range->bytes, DVM_CHANNEL_BUS_WIRE, &response) || response.payload[0] != 1)
    {
        return 0;
    }
    if (range->write)
    {
        return response.size == 1;
    }
    range->value = H;
    return dvm_channel_value_unpack(shape, response.payload + 1, response.size - 1, &channels, &range->frame) &&
        dvm_styx_value_frame_move(&range->frame, &range->value, sizeof(range->value)) && range_value(range);
}


/* EN: Dispatch checked array metadata to the local or remote implementation.
 * RU: Передать проверенные метаданные локальной или удалённой реализации. */
static int perform_range(void *data)
{
    ArrayRange *range = data;
    if (range->write)
    {
        range->pinned = dvm_runtime_root_add(D2H(range->value));
        if (!range->pinned)
        {
            return 0;
        }
        Setmark(D2H(range->value));
    }
    if (!range->count && range->write)
    {
        return 1;
    }
    if (range->count && dvm_live_array_backed(range->array))
    {
        return remote_range(range);
    }
    return local_range(range);
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_array_range(Array *array, size_t first, size_t count, Array **value, int write)
{
    if (!value || !array || array == H || (D2H(array)->t != &Tarray && !dvm_live_array_is_view(array)) ||
        !array->t || array->t == H || array->t->size <= 0 || array->len < 0 ||
        first > (size_t)array->len || count > (size_t)array->len - first ||
        count > DVM_CHANNEL_BUS_WIRE / (size_t)array->t->size)
    {
        return 0;
    }
    ArrayRange range = {.array = array, .value = write ? *value : H, .first = first, .count = count, .write = write};
    int valid = (!write || range_value(&range)) && kprotect(perform_range, &range);
    dvm_styx_value_frame_clear(&range.frame);
    if (range.pinned)
    {
        dvm_runtime_root_remove(D2H(range.value));
    }
    dvm_live_ref_release(range.binding);
    free(range.bytes);
    if (!write)
    {
        if (valid)
        {
            *value = range.value;
        }
        else if (range.value && range.value != H)
        {
            destroy(range.value);
        }
    }
    return valid;
}


/* EN/RU: See live_ref_proxy.h. / См. live_ref_proxy.h. */
int dvm_live_array_assign(Array *destination, int64_t first, Array *source)
{
    Array *copy;
    if (!destination || !source || first < 0 || source->len < 0 ||
        first > destination->len || source->len > destination->len - first ||
        !dvm_live_array_range(source, 0, (size_t)source->len, &copy, 0))
    {
        return 0;
    }
    int valid = dvm_live_array_range(destination, (size_t)first, (size_t)copy->len, &copy, 1);
    destroy(copy);
    return valid;
}
