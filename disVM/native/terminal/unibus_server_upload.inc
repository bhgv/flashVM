/* Copyright (c) 2026 bhgv
 * EN: Stage one host-authorized Dis image on its private write fid.
 * RU: Собирать разрешённый хостом образ Dis на отдельном fid записи.
 */

typedef struct UploadFid
{
    StyxProgramUpload *slot; /* Borrowed dispatcher-owned reservation until close. */
    UploadBuffer buffer; /* Owned incomplete image with a four- or eight-byte header. */
} UploadFid;

enum
{
    UploadDispatcherClosed = 1U, /* The server has closed all fids. */
    UploadListenerClosed = 2U /* The consumer has released all borrowed staged images. */
};


/* EN: Drop uploaded images exactly once when both users of the session VFS have left.
 * RU: Снять ссылки загруженных образов один раз после выхода обоих пользователей VFS сессии. */
static void close_upload_scope(StyxUnibusServer *server, unsigned owner)
{
    unsigned closed = __atomic_fetch_or(&server->upload_scope_closed, owner, __ATOMIC_ACQ_REL);
    if (!(closed & owner) && (closed | owner) == (UploadDispatcherClosed | UploadListenerClosed))
    {
        for (size_t i = 0; i < server->program_count; i++)
        {
            if (server->uploads[i].allowed)
            {
                styxbackingfree(server->programs[i]);
                dvm_provider_release(server->uploads[i].image);
                server->programs[i] = NULL;
                server->uploads[i].image = NULL;
            }
        }
    }
}


/* EN/RU: See unibus_server.h. / См. unibus_server.h. */
int styxunibusservercloseuploadscope(StyxUnibusServer *server)
{
    StyxLaunchQueue *queue = server ? server->launches : NULL;
    if (!queue)
    {
        return 0;
    }
    fvm_port_sync_lock(queue->lock);
    int closed = queue->sealed;
    fvm_port_sync_unlock(queue->lock);
    if (closed)
    {
        close_upload_scope(server, UploadListenerClosed);
    }
    return closed;
}


/* EN: Discard incomplete data and release the exclusive writer reservation.
 * RU: Освободить неполный образ и занятый слот записи. */
static void close_upload(void *state)
{
    UploadFid *fid = state;
    fid->slot->receiving = 0;
    free(fid->buffer.bytes);
    free(fid);
}


/* EN: Accept only a fresh writer for a reserved, unpublished image.
 * RU: Разрешить одну запись для зарезервированного неопубликованного образа. */
static char *open_upload(size_t index, int mode)
{
    StyxProgramUpload *slot = &current->uploads[index];
    if (mode != OWRITE || !slot->allowed || slot->receiving || slot->image)
    {
        return Eperm;
    }
    UploadFid *fid = calloc(1, sizeof(*fid));
    if (!fid)
    {
        return Eperm;
    }
    fid->slot = slot;
    if (styxsetauxowned(&current->server, fid, close_upload) < 0)
    {
        free(fid);
        return Eperm;
    }
    slot->receiving = 1;
    return nil;
}


/* EN: Commit only the acknowledged final contiguous write. Existing readers and
 * launch tickets can then borrow the same immutable image for the session.
 * RU: Опубликовать образ при последней непрерывной записи. Чтение и билеты
 * запуска используют тот же неизменяемый образ до конца сессии. */
static char *write_upload(size_t index, const char *bytes, size_t count, vlong offset)
{
    UploadFid *fid = styxgetaux(&current->server);
    if (!fid || fid->slot != &current->uploads[index] || fid->slot->image || offset < 0)
    {
        return Ebadarg;
    }
    UploadBuffer *buffer = &fid->buffer;
    if (!buffer->header)
    {
        if (offset || (count != 4 && count != 8))
        {
            return Ebadarg;
        }
        return upload_size(buffer, (const unsigned char *)bytes, count, count, 0) ? nil : Ebadarg;
    }
    char *error = upload_copy(buffer, bytes, count, offset);
    if (error)
    {
        return error;
    }
    if (count == buffer->size - buffer->used)
    {
        Styxfile *node = styxfindfile(&current->server, FIRST_PROGRAM + index * 2);
        DVM_Provider *image = node ? current->upload(buffer->bytes, buffer->size) : NULL;
        if (image)
        {
            buffer->bytes = NULL;
            buffer->capacity = 0;
            buffer->used = buffer->size;
        }
        StyxBacking *backing = image ? styxbacking(image) : NULL;
        if (!backing)
        {
            dvm_provider_release(image);
            return Eperm;
        }
        node->d.length = buffer->size;
        current->programs[index] = backing;
        fid->slot->image = image;
        return nil;
    }
    buffer->used += count;
    return nil;
}


/* EN/RU: Queue admission synchronizes publication with the consumer. See unibus_server.h.
 * Очередь синхронизирует публикацию с получателем. См. unibus_server.h. */
DVM_Provider *styxunibuslaunchimage(StyxUnibusServer *server, const StyxLaunchTicket *ticket)
{
    size_t slot = styxunibuslaunchslot(ticket);
    return server && slot && slot <= server->program_count ? server->uploads[slot - 1].image : NULL;
}
