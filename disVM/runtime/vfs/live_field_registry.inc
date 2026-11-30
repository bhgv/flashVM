/* Copyright (c) 2026 bhgv
 * EN: Own rooted object keys through a shared native publication.
 * RU: Удерживать ключи объектов общей нативной публикацией.
 */


/* EN/RU: See live_fields.h. / См. live_fields.h. */
int dvm_live_fields_enable(DVM_CallChannels *channels, DVM_ChannelBus *bus)
{
    size_t i = 0;
    while (i < channels->count && !strchr(channels->schemas[i].shape, 'r'))
    {
        i++;
    }
    if (channels->count && i == channels->count)
    {
        return 1;
    }
    channels->live_fields = calloc(1, sizeof(DVM_LiveFields));
    if (!channels->live_fields)
    {
        return 0;
    }
    channels->live_fields->lock = fvm_port_sync_create();
    if (!channels->live_fields->lock)
    {
        free(channels->live_fields);
        channels->live_fields = NULL;
        return 0;
    }
    channels->live_fields->refs = 1;
    dvm_channel_bus_allow_live_fields(bus);
    return 1;
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
DVM_LiveFields *dvm_live_fields_share(DVM_LiveFields *fields)
{
    if (fields)
    {
        fields->shared = 1;
        __atomic_add_fetch(&fields->refs, 1, __ATOMIC_RELAXED);
    }
    return fields;
}


/* EN: Match the declared complete type to an already admitted key.
 * RU: Сверить полную схему объявленного типа с уже выданным ключом. */
static int same_shape(const char *stored, const char *type, size_t length)
{
    return strlen(stored) == length && !memcmp(stored, type, length);
}


/* EN: Resolve a published opaque key inside its exact owner table.
 * RU: Найти опубликованный непрозрачный ключ в точной таблице владельца. */
static const LiveFieldOwner *lookup_key(const DVM_LiveFields *fields, const unsigned char *key)
{
    for (size_t i = 0; fields && i < fields->count; i++)
    {
        if (!memcmp(fields->entries[i].key, key, STYX_CHANNEL_FIELD_KEY_SIZE))
        {
            return &fields->entries[i];
        }
    }
    return NULL;
}


/* EN: Copy an entry while the caller independently owns the table.
 * RU: Скопировать запись при наличии независимого удержания таблицы. */
static int load_entry(const DVM_LiveFields *fields, const unsigned char *key, LiveFieldOwner *out)
{
    if (!fields)
    {
        return 0;
    }
    fvm_port_sync_lock(fields->lock);
    const LiveFieldOwner *entry = lookup_key(fields, key);
    int found = entry != NULL;
    if (found)
    {
        *out = *entry;
    }
    fvm_port_sync_unlock(fields->lock);
    return found;
}


/* EN: Reserve space under lock while preserving all previous entries.
 * RU: Зарезервировать место под замком, сохраняя выданные записи. */
static int reserve_entry(DVM_LiveFields *fields)
{
    if (fields->count < fields->capacity)
    {
        return 1;
    }
    if (fields->capacity > SIZE_MAX / sizeof(*fields->entries) / 2)
    {
        return 0;
    }
    size_t capacity = fields->capacity ? 2 * fields->capacity : STYX_CALL_VALUES;
    LiveFieldOwner *entries = realloc(fields->entries, capacity * sizeof(*entries));
    if (!entries)
    {
        return 0;
    }
    fields->entries = entries;
    fields->capacity = capacity;
    return 1;
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
int dvm_live_fields_export(DVM_LiveFields *fields, void *object, const char *shape,
    unsigned char key[STYX_CHANNEL_FIELD_KEY_SIZE])
{
    const char *end = styxshape_end(shape);
    if (!fields || !end || end - shape > STYX_SHAPE_MAX)
    {
        return 0;
    }
    static const unsigned char empty[STYX_CHANNEL_FIELD_KEY_SIZE]; /* Leave the absent identity unissued. */
    LiveFieldOwner entry = {.object = object};
    if (!dvm_live_field_layout(shape, &entry.layout) || !dvm_vfs_entropy(entry.key, sizeof(entry.key)) ||
        !memcmp(entry.key, empty, sizeof(entry.key)) || !dvm_managed_owner_capture(object, &entry.root))
    {
        return 0;
    }
    size_t extent = (size_t)(end - shape);
    memcpy(entry.shape, shape, extent);
    fvm_port_sync_lock(fields->lock);
    size_t i = 0;
    while (i < fields->count && fields->entries[i].object != object)
    {
        i++;
    }
    int valid;
    if (i < fields->count)
    {
        valid = same_shape(fields->entries[i].shape, shape, extent);
        if (valid)
        {
            memcpy(key, fields->entries[i].key, sizeof(entry.key));
        }
    }
    else
    {
        valid = !lookup_key(fields, entry.key) && reserve_entry(fields);
        if (valid)
        {
            fields->entries[fields->count++] = entry;
            memcpy(key, entry.key, sizeof(entry.key));
            entry.root = (DVM_OwnerTransfer){0};
        }
    }
    fvm_port_sync_unlock(fields->lock);
    if (entry.root.object)
    {
        entry.root.ops->drop(entry.root.object);
    }
    return valid;
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
size_t dvm_live_fields_count(const DVM_LiveFields *fields)
{
    return fields && !fields->shared ? fields->count : 0;
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
void dvm_live_fields_truncate(DVM_LiveFields *fields, size_t count)
{
    while (fields && !fields->shared && fields->count > count)
    {
        LiveFieldOwner *entry = &fields->entries[--fields->count];
        entry->root.ops->drop(entry->root.object);
        *entry = (LiveFieldOwner){0};
    }
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
void dvm_live_fields_destroy(DVM_LiveFields *fields)
{
    if (fields && !__atomic_sub_fetch(&fields->refs, 1, __ATOMIC_ACQ_REL))
    {
        for (size_t i = 0; i < fields->count; i++)
        {
            DVM_OwnerTransfer root = fields->entries[i].root;
            root.ops->drop(root.object);
        }
        fvm_port_sync_destroy(fields->lock);
        free(fields->entries);
        free(fields);
    }
}


/* EN/RU: See live_fields.h. / См. live_fields.h. */
void *dvm_live_fields_original(const DVM_LiveFields *fields, const char *shape,
    const unsigned char key[STYX_CHANNEL_FIELD_KEY_SIZE])
{
    const char *end = styxshape_end(shape);
    LiveFieldOwner entry;
    if (!end || !load_entry(fields, key, &entry))
    {
        return NULL;
    }
    void *object = entry.object;
    return same_shape(entry.shape, shape, (size_t)(end - shape)) &&
        dvm_refcount_retain_u(&D2H(object)->ref) == DVM_REFCOUNT_LIVE ? object : NULL;
}
