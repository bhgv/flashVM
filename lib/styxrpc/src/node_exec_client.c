/* Copyright (c) 2026 bhgv
 * EN: Submit one executable node request on a private Styx fid.
 * RU: Выполнить один запрос к узлу через отдельный fid Styx.
 */
#include "styxrpc/nodes.h"
#include "client.h"
#include "node_exec_wire.h"
#include "vfs_client_internal.h"
#include <stdlib.h>
#include <string.h>


/* EN: Encode a checked count into one big-endian header word.
 * RU: Записать проверенный счётчик в слово заголовка старшим байтом вперёд. */
static void put_count(unsigned char *word, size_t value)
{
    for (size_t i = NODE_EXEC_WORD; i > 0; --i)
    {
        word[i - 1] = (unsigned char)value;
        value >>= 8;
    }
}


/* EN: Write the borrowed span at offset on the exact fid while wait is live.
 * A short write fails and the last request fragment can invoke the provider.
 * RU: Записать заимствованный блок в offset на точный fid до отмены wait.
 * Короткая запись не завершает запрос; последний фрагмент может вызвать обработчик. */
static StyxRpcIoOutcome write_span(StyxRpcVfsFile *file, size_t offset, const void *bytes,
    size_t size, StyxRpcVfsWait *wait)
{
    size_t sent;
    StyxRpcIoOutcome outcome = wait->stop ?
        styxrpc_vfs_effect_write(file, offset, bytes, size, &sent, styxrpc_vfs_control_poll, wait) :
        styxrpc_vfs_file_write(file, offset, bytes, size, &sent);
    return outcome == STYXRPC_IO_OK && sent != size ? STYXRPC_IO_FAILED : outcome;
}


/* EN: Walk the slot service, require its exact identity and open for reading
 * and writing. The caller must retire any fid in file even when admission fails.
 * RU: Найти службу слота, проверить её идентичность и открыть для чтения и
 * записи. Вызывающий закрывает fid в file и при отказе. */
static StyxRpcIoOutcome open_service(StyxClient *session, StyxRpcVfsWait *wait, StyxFid **file)
{
    StyxMeta info;
    StyxRpcIoOutcome outcome = styxrpc_vfs_control_walk(session, STYXRPC_NODE_EXEC_SERVICE, wait, file);
    if (outcome == STYXRPC_IO_OK)
    {
        outcome = styxrpc_vfs_control_stat(*file, &info, wait, STYXRPC_IO_NOT_OPEN);
    }
    if (outcome != STYXRPC_IO_OK)
    {
        return outcome;
    }
    if (info.directory || info.identity != STYXRPC_NODE_EXEC_QID ||
        strcmp(info.name, STYXRPC_NODE_EXEC_SERVICE))
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    return styxrpc_vfs_control_open(*file, STYXRPC_FILE_RDWR, wait);
}


/* EN/RU: See nodes.h. / См. nodes.h. */
StyxRpcIoOutcome styxrpc_node_exec(StyxClient *session, const char *path,
    void *bytes, size_t size, size_t *used)
{
    return styxrpc_node_exec_until(session, path, bytes, size, used, NULL, NULL);
}


/* EN/RU: See nodes.h. / См. nodes.h. */
StyxRpcIoOutcome styxrpc_node_exec_until(StyxClient *session, const char *path,
    void *bytes, size_t size, size_t *used, StyxRpcVfsStop stop, void *state)
{
    if (!used)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    *used = 0;
    if (!session || !styxrpc_vfs_visible_path(path) || (!bytes && size) || size > STYXRPC_NODE_BUFFER_MAX)
    {
        return STYXRPC_IO_NOT_OPEN;
    }
    unsigned char *reply = size ? malloc(size) : NULL;
    if (size && !reply)
    {
        return STYXRPC_IO_FAILED;
    }
    StyxFid *file = NULL;
    StyxRpcVfsWait wait = {stop, state, 0};
    StyxRpcIoOutcome outcome = open_service(session, &wait, &file);
    if (outcome == STYXRPC_IO_OK)
    {
        unsigned char header[NODE_EXEC_HEADER];
        size_t path_size = strlen(path) + 1;
        put_count(header, path_size);
        put_count(header + NODE_EXEC_WORD, size);
        outcome = write_span(file, 0, header, sizeof(header), &wait);
        if (outcome == STYXRPC_IO_OK)
        {
            outcome = write_span(file, sizeof(header), path, path_size, &wait);
        }
        if (outcome == STYXRPC_IO_OK && size)
        {
            outcome = write_span(file, sizeof(header) + path_size, bytes, size, &wait);
        }
        if (outcome == STYXRPC_IO_OK && size)
        {
            size_t received;
            outcome = styxrpc_vfs_file_read_until(file, 0, reply, size, &received,
                stop ? styxrpc_vfs_control_poll : NULL, &wait);
            if (outcome == STYXRPC_IO_OK)
            {
                memcpy(bytes, reply, received);
                *used = received;
            }
        }
    }
    styxrpc_vfs_control_close(file, &wait);
    free(reply);
    return outcome;
}
