/* Copyright (c) 2026 bhgv
 * EN: DisVM upload over ordinary Styx operations on a private fid.
 * RU: Загрузка DisVM обычными операциями Styx через отдельный fid.
 */
#include "dis_upload.h"
#include <stdio.h>
#include <string.h>

int styxdisuploadname(const char *name)
{
    static const char initial[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    size_t size = name ? strlen(name) : 0;
    return size > 4 && size <= STYX_LAUNCH_NAME_LIMIT && !strcmp(name + size - 4, ".dis") &&
        strchr(initial, name[0]) &&
        strspn(name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-") == size;
}


/* EN: Advance by confirmed prefixes without replaying uncertain writes.
 * RU: Продвигаться по подтверждённым префиксам без повтора сомнительной записи. */
static int send(StyxFid *fid, uint64_t offset, const unsigned char *bytes, size_t size)
{
    size_t sent = 0;
    while (sent < size)
    {
        StyxTransfer result;
        styxclientwrite(fid, offset + sent, bytes + sent, size - sent, &result);
        if (result.uncertain || !result.confirmed)
        {
            return -1;
        }
        if (!result.success || !result.count || result.count > size - sent)
        {
            return 0;
        }
        sent += result.count;
    }
    return 1;
}


int styxdisupload(StyxClient *client, const char *name, uint64_t size,
    StyxDisUploadRead read, void *state)
{
    if (!client || !read || !styxdisuploadname(name) || !size || size > INT64_MAX - 8)
    {
        return 0;
    }
    char path[sizeof(STYX_LAUNCH_PROGRAMS) + sizeof(STYX_LAUNCH_UPLOAD_PREFIX) + STYX_LAUNCH_NAME_LIMIT];
    snprintf(path, sizeof(path), "%s/%s%s", STYX_LAUNCH_PROGRAMS, STYX_LAUNCH_UPLOAD_PREFIX, name);
    StyxFid *fid = styxclientwalk(client, path);
    unsigned char header[8];
    for (size_t i = 0; i < sizeof(header); i++)
    {
        header[sizeof(header) - i - 1] = (unsigned char)(size >> (8 * i));
    }
    /* EN/RU: Keep the original framing for peers with the four-byte header. */
    size_t width = size <= UINT32_MAX ? 4 : sizeof(header);
    int status = fid && styxclientopen(fid, 1) ?
        send(fid, 0, header + sizeof(header) - width, width) : 0;
    unsigned char bytes[32768];
    uint64_t used = 0;
    while (status == 1 && used < size)
    {
        size_t capacity = size - used < sizeof(bytes) ? (size_t)(size - used) : sizeof(bytes);
        size_t count = read(state, bytes, capacity);
        status = count && count <= capacity ? send(fid, width + used, bytes, count) : 0;
        used += status == 1 ? count : 0;
    }
    styxclientclunk(fid);
    return status;
}
