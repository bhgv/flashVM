/* Copyright (c) 2026 bhgv
 * EN: Validate bounded reference definitions and aliases.
 * RU: Проверка ограниченных определений и алиасов ссылок.
 */


typedef struct RefKeys
{
    const char *type[STYX_CALL_REF_KEYS]; /* First occurrence of each object schema. */
    StyxRefDefinition *definitions; /* Optional definitions indexed by wire identity. */
    size_t count; /* Number of reserved snapshot indices. */
    size_t limit; /* Maximum count, or zero for the standalone limit. */
    int nested; /* Result traversal may define references inside values. */
    int channel_refs; /* A live caller-owned reference is scoped to a channel element. */
    int message_grants; /* Allow nested keys belonging to a reverse grant. */
    int exported_channels; /* Fresh provider capabilities are valid in the return only. */
    int (*channel)(const void *, const char *, uint32_t); /* Optional capability admission in this graph. */
    int (*route)(void *, const char *, const FVM_SRecord *); /* Typed wire leaf visitor. */
    void *route_context; /* Borrowed visitor context. */
    const void *channel_context; /* Borrowed admissions table for the visitor. */
} RefKeys;


/* EN: Validate one tuple's exact arity or one array's homogeneous record sequence.
 * RU: Проверить точное число полей кортежа или однородную последовательность массива. */
static int managed_children(const char *shape, const unsigned char *bytes, size_t size, unsigned array,
    unsigned depth, RefKeys *keys);


/* EN: Extract the fields of a ref ADT as a value-list schema.
 * RU: Получить схему списка полей объекта ref ADT. */
int styxmanaged_result_ref_fields(const char *shape, char fields[STYX_SHAPE_MAX + 1])
{
    const char *end = shape && *shape == 'r' ? styxshape_end(shape) : NULL;
    if (!end || end - shape <= 3 || end - shape > STYX_SHAPE_MAX)
    {
        return 0;
    }
    size_t n = (size_t)(end - shape) - 3;
    fields[0] = '(';
    memcpy(fields + 1, shape + 2, n);
    fields[n + 1] = ')';
    fields[n + 2] = 0;
    return 1;
}


/* EN/RU: See call_record.h. / См. call_record.h. */
int styxmanaged_ref_fields(const char *shape, char fields[STYX_SHAPE_MAX + 1])
{
    return styxmanaged_result_ref_fields(shape, fields) && !strpbrk(fields, "rh");
}


/* EN: Claim a new reference index or verify an earlier index with the same schema.
 * RU: Принять новый индекс ссылки либо сверить схему ранее объявленного индекса. */
static int managed_ref(const char *shape, const FVM_SRecord *value, unsigned depth, RefKeys *keys)
{
    int retained = value->tag == STYX_MANAGED_RETAINED_REF_TAG;
    int grant = value->tag == STYX_MANAGED_LIVE_GRANT_TAG || retained;
    int live = value->tag == STYX_MANAGED_LIVE_REF_TAG || grant;
    if ((value->tag != STYX_MANAGED_REF_TAG && !live) || !value->size)
    {
        return 0;
    }
    size_t index = value->payload[0];
    if (live)
    {
        static const unsigned char empty[STYX_CHANNEL_FIELD_KEY_SIZE]; /* A zero key reserves no object. */
        size_t address = STYX_CHANNEL_FIELD_ADDRESS_SIZE;
        if (!keys->channel_refs || *shape != 'r' || index != keys->count ||
            index >= keys->limit || value->size < address ||
            !memcmp(value->payload + 1, empty, sizeof(empty)))
        {
            return 0;
        }
        size_t route = value->size - address;
        if (grant ? !((route == 4 && value->payload[address] >= 128) ||
            (!retained && route == STYX_CHANNEL_EXPORT_TOKEN_SIZE &&
                memcmp(value->payload + address, empty, STYX_CHANNEL_EXPORT_TOKEN_SIZE))) : route != 0)
        {
            return 0;
        }
        keys->type[keys->count++] = shape;
        return 1;
    }
    if (index < keys->count)
    {
        const char *first = keys->type[index];
        if (!first)
        {
            return 0;
        }
        size_t length = (size_t)(styxshape_end(first) - first);
        return value->size == 1 && (size_t)(styxshape_end(shape) - shape) == length &&
            !memcmp(shape, first, length);
    }
    int table = *shape == 'h';
    char fields[STYX_SHAPE_MAX + 1];
    if (index != keys->count || index >= (keys->limit ? keys->limit : STYX_CALL_LEGACY_REF_KEYS) ||
        (table ? !keys->nested : !styxmanaged_result_ref_fields(shape, fields) ||
            (!keys->nested && strpbrk(fields, "rh"))))
    {
        return 0;
    }
    keys->type[keys->count++] = NULL;
    if (table ? !styxmanaged_table_visit(value->payload + 1, value->size - 1, 0, NULL, NULL) :
        !managed_children(shape + 2, value->payload + 1, value->size - 1, 0, depth + 1, keys))
    {
        return 0;
    }
    keys->type[index] = shape;
    if (keys->definitions)
    {
        keys->definitions[index] = (StyxRefDefinition){shape, *value};
    }
    return 1;
}
