/* Copyright (c) 2026 bhgv
 * EN: Read the public interface from a pinned, opened Dis file without loading it.
 * RU: Чтение открытого интерфейса удерживаемого файла Dis без его загрузки.
 */
#include "styxrpc/module_client.h"
#include <stdlib.h>
#include <string.h>


/* EN: Read exactly size bytes, preserving the stop decision and keeping file borrowed.
 * RU: Прочитать ровно size байт, сохранив исход отмены и заимствованный файл. */
static StyxRpcStatus exact_read(StyxRpcVfsFile *file, uint64_t offset, void *bytes,
    size_t size, StyxRpcModuleStop stop, void *state)
{
    size_t received;
    StyxRpcIoOutcome status = styxrpc_vfs_file_read_until(file, offset, bytes, size, &received, stop, state);
    return status == STYXRPC_IO_CANCELLED ? STYXRPC_CANCELLED :
        status == STYXRPC_IO_OK && received == size ? STYXRPC_OK : STYXRPC_INVALID;
}


/* EN: Inspect an opened raw description after finding no packed footer.
 * RU: Проверить готовое описание при отсутствии сжатой секции. */
static StyxRpcStatus raw_description(StyxRpcVfsFile *file, uint64_t length, StyxRpcDisBytes *out,
    StyxRpcModuleStop stop, void *state)
{
    unsigned char marker[sizeof(STYXRPC_DIS_INFO_MAGIC) - 1];
    if (length < sizeof(marker))
    {
        *out = (StyxRpcDisBytes){0};
        return STYXRPC_OK;
    }
    StyxRpcStatus read = exact_read(file, 0, marker, sizeof(marker), stop, state);
    if (read != STYXRPC_OK)
    {
        return read;
    }
    if (memcmp(marker, STYXRPC_DIS_INFO_MAGIC, sizeof(marker)))
    {
        *out = (StyxRpcDisBytes){0};
        return STYXRPC_OK;
    }
    if (length < STYXRPC_DIS_INFO_HEADER || length > STYXRPC_DIS_INFO_LIMIT)
    {
        return STYXRPC_INVALID;
    }
    unsigned char *bytes = malloc((size_t)length);
    if (!bytes)
    {
        return STYXRPC_INVALID;
    }
    read = exact_read(file, 0, bytes, (size_t)length, stop, state);
    StyxRpcDisInfo info;
    if (read == STYXRPC_OK && styxrpc_dis_info_parse(bytes, (size_t)length, &info))
    {
        *out = (StyxRpcDisBytes){bytes, (size_t)length};
        return STYXRPC_OK;
    }
    free(bytes);
    return read == STYXRPC_CANCELLED ? read : STYXRPC_INVALID;
}


/* EN/RU: See module_client.h. / См. module_client.h. */
StyxRpcStatus styxrpc_module_info_file_until(StyxRpcVfsFile *file, StyxRpcDisBytes *out,
    StyxRpcModuleStop stop, void *state)
{
    if (!file || !out)
    {
        return STYXRPC_INVALID;
    }
    StyxRpcFileInfo info;
    StyxRpcIoOutcome status = styxrpc_vfs_file_stat_until(file, &info, stop, state);
    if (status != STYXRPC_IO_OK || info.directory)
    {
        return status == STYXRPC_IO_CANCELLED ? STYXRPC_CANCELLED : STYXRPC_INVALID;
    }
    unsigned char tail[STYXRPC_DIS_INFO_TAIL];
    if (info.length < sizeof(tail))
    {
        return raw_description(file, info.length, out, stop, state);
    }
    uint64_t end = info.length - sizeof(tail);
    StyxRpcStatus read = exact_read(file, end, tail, sizeof(tail), stop, state);
    if (read != STYXRPC_OK)
    {
        return read;
    }
    size_t size;
    int has_info = styxrpc_dis_info_tail(tail, sizeof(tail), &size);
    if (!has_info)
    {
        return raw_description(file, info.length, out, stop, state);
    }
    if (has_info < 0 || size > end)
    {
        return STYXRPC_INVALID;
    }
    unsigned char *bytes = malloc(size);
    if (!bytes)
    {
        return STYXRPC_INVALID;
    }
    read = exact_read(file, end - size, bytes, size, stop, state);
    int valid = read == STYXRPC_OK && styxrpc_dis_info_section(bytes, size, out);
    free(bytes);
    return valid ? STYXRPC_OK : read == STYXRPC_CANCELLED ? read : STYXRPC_INVALID;
}
