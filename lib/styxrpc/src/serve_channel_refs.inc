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
    int retention; /* Read-only fid that holds the owner but carries no requests. */
} RefFieldFile;


#include "channel_field_service.inc"


/* EN: Retention fids carry no buffers. A read/write fid accepts one operation.
 * RU: Fid удержания без буферов. Fid чтения и записи принимает одну операцию. */
static int ref_open(void *state, unsigned access, void **cookie)
{
    *cookie = NULL;
    ChannelRefGrant *grant = state;
    int retention = access == STYXRPC_READ;
    if (retention && !grant->owner.pin)
    {
        return 1;
    }
    if (!retention && access != (STYXRPC_READ | STYXRPC_WRITE))
    {
        return 0;
    }
    RefFieldFile *file = calloc(1, sizeof(*file));
    if (!file)
    {
        return 0;
    }
    file->grant = grant;
    file->retention = retention;
    if (retention)
    {
        grant->owner.pin(grant->owner.context, 1);
    }
    *cookie = file;
    return 1;
}


/* EN: Commit at most one complete request, with a cached confirmed result.
 * RU: Один раз применить полный запрос и сохранить подтверждённый ответ. */
static int ref_write(void *cookie, uint64_t offset, const void *bytes, size_t size, size_t *written)
{
    RefFieldFile *file = cookie;
    if (!file || file->retention || file->size || offset != file->received || size > STYXRPC_MANAGED_LIMIT - file->received)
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
    if (!ref_reply(&file->grant->owner, &field, file->reply, &file->size))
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
        if (file->retention)
        {
            const StyxRpcChannelRef *owner = &file->grant->owner;
            owner->pin(owner->context, 0);
        }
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
    if (!owner || !owner->access || !memcmp(owner->key, zero, sizeof(zero)) || index > UINT8_MAX || !bytes || !used)
    {
        return STYXRPC_INVALID;
    }
    if (!server && !pid)
    {
        unsigned char id = (unsigned char)index;
        return fvm_srecord_write_pair(STYX_MANAGED_LIVE_REF_TAG, &id, 1, owner->key, sizeof(owner->key),
            bytes, capacity, used) == FVM_S_OK ? STYXRPC_OK : STYXRPC_INVALID;
    }
    if (!server || !server->programs || active == server || !pid)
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
        grant->owner.pin == owner->pin && !memcmp(grant->owner.key, owner->key, sizeof(owner->key)))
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
