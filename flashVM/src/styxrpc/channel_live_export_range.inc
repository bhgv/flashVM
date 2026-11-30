/* Copyright (c) 2026 bhgv
 * [GC:] EN: Read or commit one typed span of a published array.
 * RU: Прочитать или записать один типизированный диапазон выданного массива.
 */

/* [GC:] EN: Read all values before exposing or replacing a span.
 * RU: Прочитать все значения до выдачи или замены диапазона. */
static int read_span(FVM_Context *context, FVM_GCRootScope *roots, FVM_Object *object,
    uint32_t first, uint32_t count, FVM_Value *items)
{
    uint32_t i;
    for (i = 0; i < count; ++i)
    {
        char name[11];
        snprintf(name, sizeof(name), "%u", (unsigned)(first + i));
        if (fvm_object_get(context, object, name, items + i) != FVM_OK ||
            items[i].type == FVM_VALUE_UNDEFINED || fvm_gc_roots_add(roots, items + i) != FVM_OK)
        {
            return 0;
        }
    }
    return 1;
}


/* [GC:] EN: Decode and validate the whole span before changing its original array.
 * RU: Разобрать и проверить весь диапазон до изменения исходного массива. */
static int replace_span(PublishedRef *ref, FVM_GCRootScope *roots, FVM_StyxRefs *refs, const FieldSlot *slot,
    FVM_Object *object, const StyxRpcFieldRequest *request, FVM_Value *items)
{
    FVM_SRecord record;
    FVM_Value value, length, discarded;
    size_t consumed;
    unsigned count;
    if (fvm_srecord_read(request->value, request->size, request->size, &record, &consumed) != FVM_S_OK ||
        consumed != request->size || record.tag != STYXRPC_CHANNEL_ELEMENT_TAG ||
        !fvm_styxrpc_values_decode_at(ref->context, roots, refs, slot->shape, slot->position - 1U,
            &record, &value, 1, &count) || count != 1 || value.type != FVM_VALUE_OBJECT ||
        fvm_object_get(ref->context, value.object, "length", &length) != FVM_OK ||
        length.type != FVM_VALUE_NUMBER || length.number != (double)slot->count)
    {
        return 0;
    }
    if (slot->owner)
    {
        return set_field(ref->context, object, 1, &value, &discarded, (void *)slot) == FVM_OK;
    }
    return read_span(ref->context, roots, value.object, 0, slot->count, items) &&
        fvm_styxrpc_channel_array_replace(ref->context, object, slot->index, items, slot->count);
}


/* [GC:] EN: Make a shallow snapshot or relay one whole range on the original route.
 * RU: Снять поверхностный снимок или передать целый диапазон по исходному маршруту. */
static int snapshot_span(PublishedRef *ref, FVM_GCRootScope *roots, const FieldSlot *slot,
    FVM_Object *object, FVM_Value *items, FVM_Value *value)
{
    return (slot->owner ? get_field(ref->context, object, 0, NULL, value, (void *)slot) == FVM_OK :
        read_span(ref->context, roots, object, slot->index, slot->count, items) &&
        fvm_exec_literal_array(ref->context, slot->count, items, value) == FVM_OK) &&
        fvm_gc_roots_add(roots, value) == FVM_OK;
}


/* [GC:] EN: Transfer the checked array span through the same graph codec as other fields.
 * RU: Передать проверенный диапазон тем же кодеком графа, что и прочие поля. */
static StyxRpcStatus transfer_range(PublishedRef *ref, FVM_GCRootScope *roots, const PublishedMember *member,
    const StyxRpcFieldRequest *request, void *reply, size_t capacity, size_t *used)
{
    FieldSlot slot = {0};
    FVM_StyxRefs refs = {0};
    FVM_Value *items = NULL;
    FVM_Context *context = ref->context;
    size_t size = strlen(member->type);
    int valid = 0;
    unsigned limit = !strcmp(member->type, "a[y]") ? STYXRPC_NAMED_CARRIER_MAX : FVM_STYXRPC_ARRAY_ITEMS;
    if (member->type[0] != 'a' || size + 3U > sizeof(slot.shape) || request->index > member->length ||
        request->count > member->length - request->index || request->count > limit)
    {
        return STYXRPC_REMOTE_ERROR;
    }
    slot.position = member->position;
    if (fvm_styxrpc_channel_array(context, member->object))
    {
        void *payload;
        const ChannelArray *upstream;
        if (fvm_userdata_get(context, member->object, &payload) != FVM_OK)
        {
            return STYXRPC_REMOTE_ERROR;
        }
        upstream = payload;
        slot = upstream->element;
        if (!slot.count && slot.position != STYXRPC_REF_NAMES_NONE)
        {
            slot.position -= 2U;
        }
    }
    else
    {
        items = malloc(request->count * sizeof(*items));
        if (!items)
        {
            return STYXRPC_REMOTE_ERROR;
        }
    }
    slot.index = request->index;
    slot.count = request->count;
    slot.shape[0] = '(';
    memcpy(slot.shape + 1, member->type, size);
    slot.shape[size + 1] = ')';
    slot.shape[size + 2] = 0;
    refs.names = ref->set->names;
    refs.channel_context = ref;
    refs.encode_live = publish_child;
    refs.decode_live = receive_child;
    if (fvm_styxrpc_graph_init(&refs))
    {
        if (request->value)
        {
            valid = replace_span(ref, roots, &refs, &slot, member->object, request, items);
        }
        else
        {
            FVM_Value snapshot;
            size_t extent;
            unsigned char *body = malloc(capacity);
            valid = body && snapshot_span(ref, roots, &slot, member->object, items, &snapshot) &&
                fvm_styxrpc_values_encode_at(context, roots, &refs, slot.shape, member->position - 1U,
                    &snapshot, 1, body, capacity, &extent) &&
                fvm_srecord_write(STYXRPC_CHANNEL_ELEMENT_TAG, body, extent, reply, capacity, used) == FVM_S_OK;
            free(body);
        }
        fvm_styxrpc_graph_clear(&refs);
    }
    free(items);
    return valid ? STYXRPC_OK : STYXRPC_REMOTE_ERROR;
}
