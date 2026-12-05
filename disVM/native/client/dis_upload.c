/* Copyright (c) 2026 bhgv
 * EN: Send program and RAM VFS uploads on independent Styx fids.
 * RU: Передавать программы и файлы VFS в память по отдельным fid Styx.
 */
#include "dis_upload.h"
#include <stdio.h>
#include <string.h>


/* EN/RU: See dis_upload.h. / См. dis_upload.h. */
int styxdisuploadname(const char *name)
{
    static const char initial[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    size_t size = name ? strlen(name) : 0;
    return size > 4 && size <= STYX_LAUNCH_NAME_LIMIT && !strcmp(name + size - 4, ".dis") &&
        strchr(initial, name[0]) &&
        strspn(name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789._-") == size;
}


/* EN/RU: See dis_upload.h. / См. dis_upload.h. */
int styxfileuploadname(const char *name)
{
    size_t length = name ? strlen(name) : 0;
    if (!length || length > STYX_RAM_NAME_LIMIT || !strcmp(name, ".") ||
        !strcmp(name, "..") || !strcmp(name, STYX_RAM_UPLOAD))
    {
        return 0;
    }
    for (size_t i = 0; i < length; i++)
    {
        unsigned char byte = (unsigned char)name[i];
        if (byte == '/' || byte == '\\' || byte < 32 || byte == 127)
        {
            return 0;
        }
    }
    return 1;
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


/* EN: Open the exact upload node, write its single header and stream the confirmed prefix.
 * RU: Открыть точный узел загрузки, записать единый заголовок и передать подтверждённый префикс. */
static int upload(StyxClient *client, const char *path, const unsigned char *header, size_t width,
    uint64_t size, StyxDisUploadRead read, void *state)
{
    StyxFid *fid = styxclientwalk(client, path);
    int status = 0;
    if (fid && styxclientopen(fid, 1) && width <= styxclientfidiounit(fid))
    {
        StyxTransfer result;
        styxclientwrite(fid, 0, header, width, &result);
        status = result.uncertain || !result.confirmed ? -1 :
            result.success && result.count == width;
    }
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


/* EN: Encode a full unsigned size in eight borrowed output bytes.
 * RU: Записать полный беззнаковый размер в восемь заимствованных байтов. */
static void size_header(unsigned char *header, uint64_t size)
{
    for (size_t i = 0; i < 8; i++)
    {
        header[7 - i] = (unsigned char)(size >> (8 * i));
    }
}


/* EN/RU: See dis_upload.h. / См. dis_upload.h. */
int styxdisupload(StyxClient *client, const char *name, uint64_t size,
    StyxDisUploadRead read, void *state)
{
    if (!client || !read || !styxdisuploadname(name) || !size || size > INT64_MAX - 8)
    {
        return 0;
    }
    char path[sizeof(STYX_LAUNCH_PROGRAMS) + sizeof(STYX_LAUNCH_UPLOAD_PREFIX) + STYX_LAUNCH_NAME_LIMIT];
    snprintf(path, sizeof(path), "%s/%s%s", STYX_LAUNCH_PROGRAMS, STYX_LAUNCH_UPLOAD_PREFIX, name);
    unsigned char header[8];
    size_header(header, size);
    size_t width = size <= UINT32_MAX ? 4 : sizeof(header);
    return upload(client, path, header + sizeof(header) - width, width, size, read, state);
}


/* EN/RU: See dis_upload.h. / См. dis_upload.h. */
int styxfileupload(StyxClient *client, const char *name, uint64_t size,
    StyxDisUploadRead read, void *state)
{
    if (!client || (size && !read) || !styxfileuploadname(name))
    {
        return 0;
    }
    size_t length = strlen(name);
    size_t width = STYX_RAM_HEADER + length;
    if (size > INT64_MAX - width)
    {
        return 0;
    }
    unsigned char header[STYX_RAM_HEADER + STYX_RAM_NAME_LIMIT];
    size_header(header, size);
    header[8] = (unsigned char)(length >> 8);
    header[9] = (unsigned char)length;
    memcpy(header + STYX_RAM_HEADER, name, length);
    return upload(client, STYX_RAM_FILES "/" STYX_RAM_UPLOAD, header, width, size, read, state);
}
