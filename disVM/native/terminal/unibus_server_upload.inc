/* Copyright (c) 2026 bhgv
 * EN: Stage one host-authorized Dis image on its private write fid.
 * RU: Собирать разрешённый хостом образ Dis на отдельном fid записи.
 */

typedef struct UploadFid
{
    StyxProgramUpload *slot; /* Borrowed dispatcher-owned reservation until close. */
    unsigned char *bytes; /* Owned incomplete native image. */
    size_t size; /* Exact declared byte length, zero before the header. */
    size_t used; /* Accepted contiguous image prefix. */
} UploadFid;


/* EN: Discard incomplete data and release the exclusive writer reservation.
 * RU: Освободить неполный образ и занятый слот записи. */
static void close_upload(void *state)
{
    UploadFid *fid = state;
    fid->slot->receiving = 0;
    free(fid->bytes);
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
    if (!fid || fid->slot->image || offset < 0)
    {
        return Ebadarg;
    }
    if (!fid->size)
    {
        if (offset || count != 4)
        {
            return Ebadarg;
        }
        const unsigned char *header = (const unsigned char *)bytes;
        uint32_t size = (uint32_t)header[0] << 24 | (uint32_t)header[1] << 16 |
            (uint32_t)header[2] << 8 | header[3];
        if (!size || size > current->upload_limit || !(fid->bytes = malloc(size)))
        {
            return Ebadarg;
        }
        fid->size = size;
        return nil;
    }
    if ((uvlong)offset != fid->used + 4 || !count || count > fid->size - fid->used)
    {
        return Ebadarg;
    }
    memcpy(fid->bytes + fid->used, bytes, count);
    if (count == fid->size - fid->used)
    {
        Styxfile *node = styxfindfile(&current->server, FIRST_PROGRAM + index * 2);
        DVM_Provider *image = node ? current->upload(fid->bytes, fid->size) : NULL;
        StyxBacking *backing = image ? styxbacking(image) : NULL;
        if (!backing)
        {
            dvm_provider_release(image);
            return Eperm;
        }
        node->d.length = fid->size;
        current->programs[index] = backing;
        fid->slot->image = image;
        free(fid->bytes);
        fid->bytes = NULL;
    }
    fid->used += count;
    return nil;
}


/* EN/RU: Queue admission synchronizes publication with the consumer. See unibus_server.h.
 * Очередь синхронизирует публикацию с получателем. См. unibus_server.h. */
DVM_Provider *styxunibuslaunchimage(StyxUnibusServer *server, const StyxLaunchTicket *ticket)
{
    size_t slot = styxunibuslaunchslot(ticket);
    return server && slot && slot <= server->program_count ? server->uploads[slot - 1].image : NULL;
}
