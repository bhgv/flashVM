/* Copyright (c) 2026 bhgv
 * [GC:] EN: Route ordinary indexing through the captured array's stable key.
 * RU: Направлять обычную индексацию по постоянному ключу полученного массива.
 */

typedef struct ChannelArray
{
    FVM_SRecord view; /* A stable array key and length, owned inline below. */
    unsigned char address[STYXRPC_FIELD_KEY_SIZE + 4U]; /* Exact issued view body. */
    uint32_t length; /* Fixed length at issuance. */
    FieldSlot element; /* Shared type and route, copied for each indexed call. */
} ChannelArray;

static FVM_Result get_field(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);
static FVM_Result set_field(FVM_Context *, FVM_Object *, unsigned, const FVM_Value *, FVM_Value *, void *);


/* EN/RU: See channel_private.h. / См. channel_private.h. */
void fvm_styxrpc_channel_array_release(void *state)
{
    ChannelArray *array = state;
    fvm_styxrpc_channel_live_release(array->element.owner);
    free(array);
}


/* EN: Decode an exact, in-bounds unsigned property index.
 * RU: Прочитать точный беззнаковый индекс свойства в пределах массива. */
static int array_index(const ChannelArray *array, const FVM_Value *key, uint32_t *index)
{
    size_t size, i;
    uint32_t value = 0;
    if (key->type != FVM_VALUE_STRING || !key->string)
    {
        return 0;
    }
    size = fvm_value_string_size(key);
    if (!size || size > 10U || (size > 1U && key->string[0] == '0'))
    {
        return 0;
    }
    for (i = 0; i < size; ++i)
    {
        unsigned digit = (unsigned)(key->string[i] - '0');
        if (digit > 9U || value > (UINT32_MAX - digit) / 10U)
        {
            return 0;
        }
        value = value * 10U + digit;
    }
    *index = value;
    return value < array->length;
}


/* [GC:] EN: Read an element using the same typed decoder as an ADT field.
 * RU: Прочитать элемент тем же декодером типов, что и поле ADT. */
static FVM_Result array_get(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *arguments, FVM_Value *out, void *state)
{
    const ChannelArray *array = state;
    FieldSlot element = array->element;
    if (argc != 3U || !array_index(array, arguments + 2, &element.index))
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    if (element.count)
    {
        FVM_Value span;
        FVM_GCRootScope *roots;
        FVM_Result status = fvm_gc_roots_begin(context, &roots);
        if (status == FVM_OK)
        {
            status = get_field(context, self, 0, NULL, &span, &element);
            if (status == FVM_OK)
            {
                status = fvm_gc_roots_add(roots, &span);
            }
            if (status == FVM_OK)
            {
                status = fvm_object_get(context, span.object, "0", out);
            }
            fvm_gc_roots_end(roots);
        }
        return status;
    }
    return get_field(context, self, 0, NULL, out, &element);
}


/* [GC:] EN: Replace exactly the requested element under its issued key.
 * RU: Заменить только запрошенный элемент по выданному ключу. */
static FVM_Result array_set(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *arguments, FVM_Value *out, void *state)
{
    const ChannelArray *array = state;
    FieldSlot element = array->element;
    if (argc != 4U || !array_index(array, arguments + 2, &element.index))
    {
        return fvm_styxrpc_managed_fail(context, "Live array index is out of bounds");
    }
    if (element.count)
    {
        FVM_Value span;
        FVM_GCRootScope *roots;
        FVM_Result status = fvm_gc_roots_begin(context, &roots);
        if (status == FVM_OK)
        {
            status = fvm_exec_literal_array(context, 1, arguments + 3, &span);
            if (status == FVM_OK)
            {
                status = fvm_gc_roots_add(roots, &span);
            }
            if (status == FVM_OK)
            {
                status = set_field(context, self, 1, &span, out, &element);
            }
            fvm_gc_roots_end(roots);
        }
        return status;
    }
    return set_field(context, self, 1, arguments + 3, out, &element);
}


/* [GC:] EN: Keep the originating reference route alive independently of the ADT.
 * RU: Удерживать маршрут исходной ссылки независимо от оболочки ADT. */
static int decode_array(FVM_Context *context, FVM_GCRootScope *roots, const FieldSlot *slot,
    const StyxRpcChannelResult *result, FVM_Value *out)
{
    FVM_SRecord view;
    size_t used, child;
    ChannelArray *array;
    FVM_Value length, meta;
    const unsigned char *bytes;
    if (fvm_srecord_read(result->value, result->size, result->size, &view, &used) != FVM_S_OK ||
        used != result->size)
    {
        return 0;
    }
    fvm_value_undefined(out);
    if (view.tag == STYXRPC_VALUE_NIL && !view.size)
    {
        out->type = FVM_VALUE_NULL;
        return 1;
    }
    if (view.tag != STYXRPC_VALUE_ARRAY_VIEW || view.size != STYXRPC_FIELD_KEY_SIZE + 4U ||
        slot->owner->references == SIZE_MAX)
    {
        return 0;
    }
    array = calloc(1, sizeof(*array));
    if (!array)
    {
        return 0;
    }
    out->type = FVM_VALUE_OBJECT;
    if (fvm_object_create(context, &out->object) != FVM_OK || fvm_gc_roots_add(roots, out) != FVM_OK ||
        fvm_userdata_attach(context, out->object, array, fvm_styxrpc_channel_array_release) != FVM_OK)
    {
        free(array);
        return 0;
    }
    ++slot->owner->references;
    array->view = view;
    array->view.payload = array->address;
    memcpy(array->address, view.payload, view.size);
    bytes = array->address + STYXRPC_FIELD_KEY_SIZE;
    array->length = (uint32_t)bytes[0] << 24 | (uint32_t)bytes[1] << 16 | (uint32_t)bytes[2] << 8 | bytes[3];
    array->element.owner = slot->owner;
    array->element.array = &array->view;
    if (slot->shape[3] == '(')
    {
        array->element.position = slot->position;
        array->element.count = 1;
        strcpy(array->element.shape, slot->shape);
    }
    else
    {
        array->element.position = slot->position == STYXRPC_REF_NAMES_NONE ? slot->position : slot->position + 2U;
        child = (size_t)(fvm_styxrpc_type_end(slot->shape + 3) - (slot->shape + 3));
        array->element.shape[0] = '(';
        memcpy(array->element.shape + 1, slot->shape + 3, child);
        array->element.shape[child + 1] = ')';
    }

    fvm_value_number(&length, array->length);
    fvm_value_undefined(&meta);
    meta.type = FVM_VALUE_OBJECT;
    return fvm_object_set(context, out->object, "length", &length) == FVM_OK &&
        fvm_object_set_property_flags(context, out->object, "length",
            FVM_PROPERTY_READ_ONLY | FVM_PROPERTY_DONT_DELETE, 0) == FVM_OK &&
        fvm_object_create(context, &meta.object) == FVM_OK && fvm_gc_roots_add(roots, &meta) == FVM_OK &&
        fvm_value_set_metatable(context, out, meta.object) == FVM_OK &&
        fvm_meta_register_rooted(context, meta.object, "__index", array_get, array, out->object) == FVM_OK &&
        fvm_meta_register_rooted(context, meta.object, "__newindex", array_set, array, out->object) == FVM_OK;
}
