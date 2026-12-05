/* Copyright (c) 2026 bhgv
 * EN: Copy a local Dis image to an explicitly reserved peer RAM slot.
 * RU: Скопировать локальный образ Dis в явно зарезервированный слот RAM узла.
 */

/* EN: Advance only by confirmed prefixes. An uncertain write is never replayed.
 * RU: Продвигаться только по подтверждённым префиксам. Не повторять сомнительную запись. */
static int send_upload_bytes(StyxFid *fid, size_t offset, const unsigned char *bytes, size_t size)
{
    size_t sent = 0;
    while (sent < size)
    {
        StyxTransfer result;
        styxclientwrite(fid, offset + sent, bytes + sent, size - sent, &result);
        if (!result.success || !result.confirmed || result.uncertain ||
            !result.count || result.count > size - sent)
        {
            return 0;
        }
        sent += result.count;
    }
    return 1;
}


/* EN: Freeze one bounded regular file before opening the peer's write fid.
 * RU: Снять копию одного ограниченного обычного файла до открытия fid записи. */
static int upload_program(StyxClient *client, const char *path, const char *name)
{
    FILE *source = fopen(path, "rb");
    if (!source)
    {
        return 0;
    }
    struct stat info;
    size_t size = 0;
    if (!fstat(fileno(source), &info) && S_ISREG(info.st_mode) &&
        info.st_size > 0 && (uint64_t)info.st_size < DVM_MODULE_IMAGE_LIMIT)
    {
        size = (size_t)info.st_size;
    }
    unsigned char *bytes = size ? malloc(size) : NULL;
    int ready = bytes && fread(bytes, 1, size, source) == size && fgetc(source) == EOF && !ferror(source);
    fclose(source);
    StyxFid *fid = NULL;
    if (ready)
    {
        char target[sizeof(STYX_LAUNCH_PROGRAMS) + sizeof(STYX_LAUNCH_UPLOAD_PREFIX) + STYX_LAUNCH_NAME_LIMIT];
        snprintf(target, sizeof(target), "%s/%s%s", STYX_LAUNCH_PROGRAMS, STYX_LAUNCH_UPLOAD_PREFIX, name);
        fid = styxclientwalk(client, target);
    }
    const unsigned char header[4] = {size >> 24, size >> 16, size >> 8, size};
    int sent = fid && styxclientopen(fid, 1) &&
        send_upload_bytes(fid, 0, header, sizeof(header)) &&
        send_upload_bytes(fid, sizeof(header), bytes, size);
    styxclientclunk(fid);
    free(bytes);
    return sent;
}
