/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep native keys attached to the original Flash objects during reverse field calls.
 * RU: Сопоставлять нативные ключи с исходными объектами Flash при встречных вызовах полей.
 */

/* [GC:] EN: Resolve a flattened scalar/member ordinal to a real property on the object.
 * RU: Разрешить порядковый номер скаляра или члена до свойства реального объекта. */
static int select_property(PublishedRef *ref, FVM_GCRootScope *roots, FVM_Object **object,
    const char *type, unsigned position, unsigned *ordinal, FieldSlot *slot, char *name)
{
    const char *field = type + 1;
    const char *keys[STYXRPC_REF_NAMES_FIELDS];
    unsigned named = styxrpc_ref_names_site(ref->set->names, position, keys);
    unsigned i = 0;
    if (*type == 'r')
    {
        ++field;
    }
    for (; *field && *field != ']' && *field != ')'; ++i)
    {
        const char *end = fvm_styxrpc_type_end(field);
        size_t length = (size_t)(end - field);
        unsigned at = position == STYXRPC_REF_NAMES_NONE ? position :
            position + (unsigned)(field - type);
        int present = 0;
        if (!length || length + 3U > sizeof(slot->shape))
        {
            return -1;
        }
        if (i < named && fvm_object_has_own(ref->context, *object, keys[i], &present) != FVM_OK)
        {
            return -1;
        }
        if (present)
        {
            strcpy(name, keys[i]);
        }
        else
        {
            snprintf(name, STYXRPC_REF_NAMES_KEY + 1U, "%u", i);
        }
        if (*field == '(')
        {
            FVM_Value tuple;
            FVM_Object *nested;
            int found;
            if (fvm_object_get(ref->context, *object, name, &tuple) != FVM_OK ||
                tuple.type != FVM_VALUE_OBJECT || fvm_gc_roots_add(roots, &tuple) != FVM_OK)
            {
                return -1;
            }
            nested = tuple.object;
            found = select_property(ref, roots, &nested, field, at, ordinal, slot, name);
            if (found)
            {
                *object = nested;
                return found;
            }
        }
        else if (!*ordinal)
        {
            slot->position = at;
            slot->shape[0] = '(';
            memcpy(slot->shape + 1, field, length);
            slot->shape[length + 1] = ')';
            return 1;
        }
        else
        {
            --*ordinal;
        }
        field = end;
    }
    return 0;
}


/* [GC:] EN: Use the ordinary property on a local owner or an array alias.
 * RU: Использовать обычное свойство локального владельца или алиаса массива. */
static int member_property(PublishedRef *ref, FVM_GCRootScope *roots, const PublishedMember *member,
    const StyxRpcFieldRequest *request, FVM_Object **object, FieldSlot *slot, char *name)
{
    unsigned ordinal = request->ordinal;
    *object = member->object;
    if (!request->indexed)
    {
        return member->type[0] == 'r' &&
            select_property(ref, roots, object, member->type, member->position, &ordinal, slot, name) == 1;
    }
    if (member->type[0] != 'a' || request->index >= member->length)
    {
        return 0;
    }
    snprintf(name, STYXRPC_REF_NAMES_KEY + 1U, "%u", (unsigned)request->index);
    if (member->type[2] == '(')
    {
        FVM_Value tuple;
        if (fvm_object_get(ref->context, *object, name, &tuple) != FVM_OK || tuple.type != FVM_VALUE_OBJECT ||
            fvm_gc_roots_add(roots, &tuple) != FVM_OK)
        {
            return 0;
        }
        *object = tuple.object;
        return select_property(ref, roots, object, member->type + 2, member->position + 2U,
            &ordinal, slot, name) == 1;
    }
    slot->position = member->position == STYXRPC_REF_NAMES_NONE ? member->position : member->position + 2U;
    slot->shape[0] = '(';
    memcpy(slot->shape + 1, member->type + 2, strlen(member->type + 2) - 1U);
    slot->shape[strlen(member->type) - 2U] = ')';
    return ordinal == 0;
}


/* [GC:] EN: Forward compare/write to the original owner atomically.
 * RU: Передать сравнение и запись исходному владельцу атомарно. */
static StyxRpcStatus relay_compare(const FieldSlot *slot, const StyxRpcFieldRequest *request)
{
    StyxRpcFieldTarget target = field_target(slot);
    StyxRpcChannelResult result;
    unsigned char reply[96];
    StyxRpcStatus status;
    target.expected = request->expected;
    target.expected_size = request->expected_size;
    status = styxrpc_channel_field_until(&target, request->value, request->size, reply, sizeof(reply),
        &result, slot->owner->set->wait_ms, NULL, NULL);
    return status == STYXRPC_OK && !result.selected ? STYXRPC_MORE : status;
}


/* [GC:] EN: Capture a fixed array identity and keep it after the field is assigned again.
 * RU: Захватить идентичность массива и удержать её после повторного присваивания полю. */
static int publish_array(PublishedRef *ref, FieldSlot *slot, const FVM_Value *value,
    void *reply, size_t capacity, size_t *used)
{
    PublishedMember *member;
    unsigned char payload[STYXRPC_FIELD_KEY_SIZE + 4U], *suffix = payload + STYXRPC_FIELD_KEY_SIZE;
    if (slot->shape[1] != 'a')
    {
        return 0;
    }
    if (value->type == FVM_VALUE_NULL)
    {
        return fvm_srecord_write(STYXRPC_VALUE_NIL, NULL, 0, reply, capacity, used) == FVM_S_OK;
    }
    member = publish_member(ref, value, slot->shape + 1, slot->position);
    if (!member)
    {
        return 0;
    }
    memcpy(payload, member->key, sizeof(member->key));
    suffix[0] = (unsigned char)(member->length >> 24);
    suffix[1] = (unsigned char)(member->length >> 16);
    suffix[2] = (unsigned char)(member->length >> 8);
    suffix[3] = (unsigned char)member->length;
    return fvm_srecord_write(STYXRPC_VALUE_ARRAY_VIEW, payload, sizeof(payload), reply, capacity, used) == FVM_S_OK;
}


/* [GC:] EN: Use the common typed codec for both directions of a field request.
 * RU: Использовать общий типизированный кодек в обоих направлениях запроса поля. */
static StyxRpcStatus transfer_published(PublishedRef *ref, FVM_GCRootScope *roots, FieldSlot *slot,
    FVM_Object *object, const char *name, const StyxRpcFieldRequest *request, void *reply, size_t capacity, size_t *used)
{
    FVM_StyxRefs refs = {0};
    FVM_Value value;
    unsigned count;
    int graph = graph_field(slot), valid = 0, present;
    if (!fvm_styxrpc_channel_array(ref->context, object) &&
        (fvm_object_has_own(ref->context, object, name, &present) != FVM_OK || !present))
    {
        return STYXRPC_REMOTE_ERROR;
    }
    refs.names = ref->set->names;
    refs.channel_context = ref;
    refs.encode_live = publish_child;
    refs.decode_live = receive_child;
    if (request->expected)
    {
        size_t written;
        if (graph || fvm_object_get(ref->context, object, name, &value) != FVM_OK ||
            !fvm_styxrpc_values_encode_at(ref->context, roots, &refs, slot->shape, slot->position - 1U,
                &value, 1, reply, capacity, &written))
        {
            return STYXRPC_REMOTE_ERROR;
        }
        if (written != request->expected_size || memcmp(reply, request->expected, written))
        {
            return STYXRPC_MORE;
        }
    }
    if (graph && !fvm_styxrpc_graph_init(&refs))
    {
        return STYXRPC_REMOTE_ERROR;
    }
    if (request->value)
    {
        FVM_SRecord record = {0};
        size_t consumed;
        record.payload = request->value;
        record.size = request->size;
        valid = (!graph || (fvm_srecord_read(request->value, request->size, request->size,
                    &record, &consumed) == FVM_S_OK && consumed == request->size &&
                    record.tag == STYXRPC_CHANNEL_ELEMENT_TAG)) &&
            fvm_styxrpc_values_decode_at(ref->context, roots, &refs, slot->shape, slot->position - 1U,
                &record, &value, 1, &count) && count == 1 &&
            fvm_object_set(ref->context, object, name, &value) == FVM_OK;
    }
    else if (fvm_object_get(ref->context, object, name, &value) == FVM_OK &&
        fvm_gc_roots_add(roots, &value) == FVM_OK)
    {
        if (request->view)
        {
            valid = publish_array(ref, slot, &value, reply, capacity, used);
        }
        else
        {
            unsigned char *body = graph ? malloc(capacity) : reply;
            size_t extent;
            valid = body && fvm_styxrpc_values_encode_at(ref->context, roots, &refs, slot->shape, slot->position - 1U,
                &value, 1, body, capacity, &extent);
            if (graph)
            {
                valid = valid && fvm_srecord_write(STYXRPC_CHANNEL_ELEMENT_TAG, body, extent,
                    reply, capacity, used) == FVM_S_OK;
                free(body);
            }
            else if (valid)
            {
                *used = extent;
            }
        }
    }
    fvm_styxrpc_graph_clear(&refs);
    return valid ? STYXRPC_OK : STYXRPC_REMOTE_ERROR;
}


#include "channel_live_export_range.inc"


/* [GC:] EN: Validate key, shape and index before accessing the original property.
 * RU: Проверить ключ, тип и индекс до обращения к исходному свойству. */
static StyxRpcStatus access_published(void *state, const StyxRpcFieldRequest *request,
    void *reply, size_t capacity, size_t *used)
{
    PublishedRef *ref = state;
    PublishedMember *member = published_member(ref, request->key);
    ChannelLive *upstream;
    FVM_GCRootScope *roots;
    FVM_Value previous;
    FVM_Object *object;
    FieldSlot slot = {0};
    char name[STYXRPC_REF_NAMES_KEY + 1U] = {0};
    StyxRpcStatus status = STYXRPC_REMOTE_ERROR;
    if (!member || fvm_exception_get(ref->context, &previous) != FVM_NOT_FOUND ||
        fvm_gc_roots_begin(ref->context, &roots) != FVM_OK)
    {
        return status;
    }
    upstream = fvm_styxrpc_channel_live_payload(ref->context, member->object);
    if (request->count)
    {
        status = transfer_range(ref, roots, member, request, reply, capacity, used);
    }
    else if (upstream && !request->indexed && request->ordinal < FVM_STYXRPC_REF_FIELDS &&
        upstream->fields[request->ordinal].owner)
    {
        slot = upstream->fields[request->ordinal];
        snprintf(name, sizeof(name), "%u", request->ordinal);
        status = request->expected ? relay_compare(&slot, request) :
            transfer_published(ref, roots, &slot, member->object, name, request, reply, capacity, used);
    }
    else if (request->indexed && request->expected &&
        fvm_styxrpc_channel_array(ref->context, member->object))
    {
        void *payload;
        if (request->ordinal == 0 && request->index < member->length &&
            fvm_userdata_get(ref->context, member->object, &payload) == FVM_OK)
        {
            slot = ((ChannelArray *)payload)->element;
            slot.index = request->index;
            status = relay_compare(&slot, request);
        }
    }
    else if (!upstream && member_property(ref, roots, member, request, &object, &slot, name))
    {
        status = transfer_published(ref, roots, &slot, object, name, request, reply, capacity, used);
    }
    fvm_gc_roots_end(roots);
    if (status != STYXRPC_OK)
    {
        fvm_exception_clear(ref->context);
    }
    return status;
}
