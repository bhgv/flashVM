/* Copyright (c) 2026 bhgv
 * EN: Serve retained ADT field calls using ordinary reverse UniBus fids.
 * RU: Обслуживать поля удерживаемых ADT через обычные встречные fid UniBus.
 */

typedef struct ChannelRefGrant
{
    struct ChannelRefGrant *next; /* Owned registry link, guarded by program_lock. */
    uint32_t pid; /* Registered reverse route. */
    StyxRpcChannelRef owner; /* Exact owner callbacks, borrowed context. */
} ChannelRefGrant;

typedef struct RefFieldFile
{
    const ChannelRefGrant *grant; /* Borrowed until this fid is revoked or closed. */
    unsigned char *request; /* One bounded, incrementally received S-record. */
    unsigned char *reply; /* Cached reply for positional reads. */
    size_t received; /* Extent of contiguous request bytes. */
    size_t size; /* Zero until the reply is encoded. */
} RefFieldFile;


/* EN: Parse the exact address and zero, one or two checked value records.
 * RU: Разобрать точный адрес и ноль, одну или две проверенные записи значений. */
static int ref_request(const FVM_SRecord *record, StyxRpcFieldRequest *field)
{
    unsigned long tag = record->tag;
    int view = tag == STYX_CHANNEL_ARRAY_FIELD_TAG;
    int direct = tag >= STYX_CHANNEL_FIELD_READ_TAG && tag <= STYX_CHANNEL_FIELD_COMPARE_WRITE_TAG;
    int element = tag >= STYX_CHANNEL_ELEMENT_READ_TAG && tag <= STYX_CHANNEL_ELEMENT_COMPARE_TAG;
    if (!view && !direct && !element)
    {
        return 0;
    }
    field->view = view;
    field->indexed = element || (view && record->size == STYX_CHANNEL_ELEMENT_ADDRESS_SIZE);
    size_t prefix = field->indexed ? STYX_CHANNEL_ELEMENT_ADDRESS_SIZE : STYX_CHANNEL_FIELD_ADDRESS_SIZE;
    if (record->size < prefix)
    {
        return 0;
    }
    field->ordinal = record->payload[0];
    field->key = record->payload + 1;
    if (field->indexed)
    {
        const unsigned char *i = record->payload + STYX_CHANNEL_FIELD_ADDRESS_SIZE;
        field->index = (uint32_t)i[0] << 24 | (uint32_t)i[1] << 16 | (uint32_t)i[2] << 8 | i[3];
        if (field->index == STYX_CHANNEL_FIELD_DIRECT)
        {
            return 0;
        }
    }
    int write = !view && tag != STYX_CHANNEL_FIELD_READ_TAG && tag != STYX_CHANNEL_ELEMENT_READ_TAG;
    if (!write)
    {
        return record->size == prefix;
    }
    FVM_SRecord value;
    if (tag == STYX_CHANNEL_FIELD_COMPARE_WRITE_TAG || tag == STYX_CHANNEL_ELEMENT_COMPARE_TAG)
    {
        field->expected = record->payload + prefix;
        if (fvm_srecord_read(field->expected, record->size - prefix, STYXRPC_MANAGED_LIMIT,
                &value, &field->expected_size) != FVM_S_OK)
        {
            return 0;
        }
        prefix += field->expected_size;
    }
    field->value = record->payload + prefix;
    field->size = record->size - prefix;
    size_t used;
    return fvm_srecord_read(field->value, field->size, STYXRPC_MANAGED_LIMIT, &value, &used) == FVM_S_OK &&
        used == field->size;
}


/* EN: Retention fids carry no buffers. A read/write fid accepts one operation.
 * RU: Fid удержания без буферов. Fid чтения и записи принимает одну операцию. */
static int ref_open(void *state, unsigned access, void **cookie)
{
    *cookie = NULL;
    if (access == STYXRPC_READ)
    {
        return 1;
    }
    if (access != (STYXRPC_READ | STYXRPC_WRITE))
    {
        return 0;
    }
    RefFieldFile *file = calloc(1, sizeof(*file));
    if (!file)
    {
        return 0;
    }
    file->grant = state;
    *cookie = file;
    return 1;
}


/* EN: Commit at most one complete request, with a cached confirmed result.
 * RU: Один раз применить полный запрос и сохранить подтверждённый ответ. */
static int ref_write(void *cookie, uint64_t offset, const void *bytes, size_t size, size_t *written)
{
    RefFieldFile *file = cookie;
    if (!file || file->size || offset != file->received || size > STYXRPC_MANAGED_LIMIT - file->received)
    {
        return 0;
    }
    if (!file->request)
    {
        file->request = malloc(STYXRPC_MANAGED_LIMIT);
    }
    if (!file->request)
    {
        return 0;
    }
    memcpy(file->request + file->received, bytes, size);
    file->received += size;
    FVM_SRecord record;
    size_t used;
    FVM_SResult decoded = fvm_srecord_read(file->request, file->received, STYXRPC_MANAGED_LIMIT, &record, &used);
    if (decoded == FVM_S_MORE)
    {
        *written = size;
        return 1;
    }
    StyxRpcFieldRequest field = {0};
    if (decoded != FVM_S_OK || used != file->received || !ref_request(&record, &field))
    {
        return 0;
    }

    file->reply = malloc(2U * STYXRPC_MANAGED_LIMIT);
    if (!file->reply)
    {
        return 0;
    }
    unsigned char *value = file->reply + STYXRPC_MANAGED_LIMIT;
    size_t capacity = STYXRPC_MANAGED_LIMIT - 32U;
    size_t extent = 0;
    const StyxRpcChannelRef *owner = &file->grant->owner;
    StyxRpcStatus status = owner->access(owner->context, &field, value, capacity, &extent);
    unsigned char result = 255;
    if (status == STYXRPC_OK && extent <= capacity && (field.value ? !extent :
            fvm_srecord_read(value, extent, capacity, &record, &used) == FVM_S_OK && used == extent))
    {
        result = 1;
    }
    else
    {
        result = status == STYXRPC_MORE && field.expected ? 0 : 255;
        extent = 0;
    }
    if (fvm_srecord_write_pair(STYX_CHANNEL_FIELD_REPLY_TAG, &result, 1, value, extent,
            file->reply, STYXRPC_MANAGED_LIMIT, &file->size) != FVM_S_OK)
    {
        return 0;
    }
    *written = size;
    return 1;
}


/* EN: Read a cached result or an empty retention fid.
 * RU: Прочитать сохранённый ответ либо пустой fid удержания. */
static int ref_read(void *cookie, uint64_t offset, void *bytes, size_t capacity, size_t *used)
{
    RefFieldFile *file = cookie;
    *used = 0;
    if (file && offset >= file->received && offset - file->received < file->size)
    {
        offset -= file->received;
        size_t remaining = file->size - (size_t)offset;
        *used = remaining < capacity ? remaining : capacity;
        memcpy(bytes, file->reply + (size_t)offset, *used);
    }
    return 1;
}


/* EN: Retire an operation after the last read or a lost connection.
 * RU: Освободить операцию после чтения или разрыва соединения. */
static void ref_close(void *cookie)
{
    RefFieldFile *file = cookie;
    if (file)
    {
        free(file->request);
        free(file->reply);
        free(file);
    }
}


/* EN/RU: See channel_ref.h. / См. channel_ref.h. */
StyxRpcStatus styxrpc_channel_ref(StyxRpcServer *server, const StyxRpcChannelRef *owner, unsigned index,
    void *bytes, size_t capacity, size_t *used, uint32_t *pid)
{
    static const unsigned char zero[STYXRPC_FIELD_KEY_SIZE];
    if (!server || !server->programs || active == server || !owner || !owner->access ||
        !memcmp(owner->key, zero, sizeof(zero)) || index > UINT8_MAX || !bytes || !used || !pid)
    {
        return STYXRPC_INVALID;
    }

    pthread_mutex_lock(&server->program_lock);
    ChannelRefGrant *grant = server->channel_refs;
    while (grant && grant->pid != *pid)
    {
        grant = grant->next;
    }
    int created = 0;
    if (!*pid)
    {
        grant = calloc(1, sizeof(*grant));
        if (grant)
        {
            StyxRpcResource resource = {grant, ref_open, ref_read, ref_write, ref_close};
            grant->owner = *owner;
            grant->pid = styxrpc_program_unibus_grant(server->programs, &resource);
            created = 1;
        }
    }
    StyxRpcStatus status = STYXRPC_INVALID;
    if (grant && grant->pid && grant->owner.access == owner->access && grant->owner.context == owner->context &&
        !memcmp(grant->owner.key, owner->key, sizeof(owner->key)))
    {
        uint32_t route = grant->pid;
        unsigned char address[STYX_CHANNEL_FIELD_ADDRESS_SIZE + 4U] = {(unsigned char)index};
        memcpy(address + 1, owner->key, sizeof(owner->key));
        unsigned char *suffix = address + STYX_CHANNEL_FIELD_ADDRESS_SIZE;
        suffix[0] = (unsigned char)(route >> 24);
        suffix[1] = (unsigned char)(route >> 16);
        suffix[2] = (unsigned char)(route >> 8);
        suffix[3] = (unsigned char)route;
        if (fvm_srecord_write(STYX_MANAGED_RETAINED_REF_TAG, address, sizeof(address), bytes, capacity, used) == FVM_S_OK)
        {
            *pid = route;
            if (created)
            {
                grant->next = server->channel_refs;
                server->channel_refs = grant;
            }
            status = STYXRPC_OK;
        }
    }
    if (created && status != STYXRPC_OK)
    {
        if (grant->pid)
        {
            styxrpc_program_unibus_revoke(server->programs, grant->pid);
        }
        free(grant);
    }
    pthread_mutex_unlock(&server->program_lock);
    return status;
}


/* EN: Forget a withdrawn PID after the program tree closes every bound fid.
 * RU: Удалить отозванный PID после закрытия всех связанных fid в дереве. */
static void retire_channel_ref(StyxRpcServer *server, uint32_t pid)
{
    ChannelRefGrant **link = &server->channel_refs;
    while (*link && (*link)->pid != pid)
    {
        link = &(*link)->next;
    }
    if (*link)
    {
        ChannelRefGrant *grant = *link;
        *link = grant->next;
        free(grant);
    }
}
