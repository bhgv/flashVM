/* Copyright (c) 2026 bhgv
 * EN: Bounded BLOB reads, transactional writes and directory cursors for SQLite.
 * RU: Ограниченное чтение BLOB, транзакционная запись и курсоры каталогов SQLite.
 */
#include "sqlite_volume.h"
#include "anchor_port.h"
#include <stdlib.h>
#include <string.h>


/* EN: Fetch current metadata for the borrowed handle's captured row, even after truncation.
 * RU: Получить текущие метаданные закреплённой строки дескриптора, в том числе после усечения. */
static FVM_Result sqlite_stream_info(void *state, FVM_FileInfo *info)
{
    SqliteHandle *handle = state;
    SqliteVolume *volume = handle->volume;
    SqliteNode node;
    fvm_port_sync_lock(volume->lock);
    FVM_Result status = dvm_volume_cancelled() ? FVM_ERROR : dvm_sqlite_node(volume, handle->opened.id, &node);
    fvm_port_sync_unlock(volume->lock);
    if (status == FVM_OK)
    {
        dvm_sqlite_node_info(volume, &node, info);
    }
    return status;
}


/* EN: Read a bounded byte range directly through SQLite's incremental BLOB API.
 * RU: Прочитать ограниченный диапазон напрямую через инкрементальный API BLOB SQLite. */
static FVM_Result sqlite_stream_read(void *state, void *bytes, size_t count, size_t *received)
{
    SqliteHandle *handle = state;
    SqliteVolume *volume = handle->volume;
    *received = 0;
    if (handle->opened.directory || !(handle->access & FVM_ACCESS_READ))
    {
        return FVM_UNSUPPORTED;
    }
    if (!count)
    {
        return FVM_OK;
    }
    sqlite3_blob *blob = NULL;
    fvm_port_sync_lock(volume->lock);
    int status = dvm_volume_cancelled() ? SQLITE_INTERRUPT :
        sqlite3_blob_open(volume->db, "main", "dvm_files", "data", handle->opened.id, 0, &blob);
    if (status == SQLITE_OK)
    {
        int length = sqlite3_blob_bytes(blob);
        if (handle->position < length)
        {
            size_t remaining = (size_t)(length - handle->position);
            count = count < remaining ? count : remaining;
            if (count > 65536)
            {
                count = 65536;
            }
            status = sqlite3_blob_read(blob, bytes, (int)count, (int)handle->position);
            if (status == SQLITE_OK)
            {
                *received = count;
                handle->position += (long)count;
            }
        }
        sqlite3_blob_close(blob);
    }
    fvm_port_sync_unlock(volume->lock);
    return status == SQLITE_OK ? FVM_OK : FVM_ERROR;
}


/* EN: Zero-extend a file if needed, in the caller's locked write transaction.
 * RU: При необходимости заполнить расширение нулями в транзакции записи вызывающего. */
static FVM_Result reserve_blob(SqliteHandle *handle, uint64_t end)
{
    SqliteVolume *volume = handle->volume;
    SqliteNode node;
    FVM_Result status = dvm_volume_cancelled() ? FVM_ERROR : dvm_sqlite_node(volume, handle->opened.id, &node);
    if (status != FVM_OK || end <= node.size)
    {
        return status;
    }
    sqlite3_stmt *query = dvm_sqlite_statement(volume,
        "UPDATE dvm_files SET data=CAST(data || zeroblob(?2) AS BLOB) WHERE id=?1", node.id);
    int ok = query && sqlite3_bind_int64(query, 2, (sqlite3_int64)(end - node.size)) == SQLITE_OK &&
        sqlite3_step(query) == SQLITE_DONE;
    sqlite3_finalize(query);
    return ok ? FVM_OK : FVM_ERROR;
}


/* EN: Write bytes and update metadata within one transaction; advance only after commit.
 * RU: Записать байты и метаданные одной транзакцией; сдвинуть курсор лишь после фиксации. */
static FVM_Result sqlite_stream_write(void *state, const void *bytes, size_t count)
{
    SqliteHandle *handle = state;
    SqliteVolume *volume = handle->volume;
    if (!volume->writable || handle->opened.directory || !(handle->access & FVM_ACCESS_WRITE))
    {
        return FVM_UNSUPPORTED;
    }
    if (!count)
    {
        return FVM_OK;
    }
    fvm_port_sync_lock(volume->lock);
    int limit = sqlite3_limit(volume->db, SQLITE_LIMIT_LENGTH, -1);
    FVM_Result status = FVM_ERROR;
    if (!dvm_volume_cancelled() && handle->position <= limit && count <= (size_t)(limit - handle->position) &&
        dvm_sqlite_exec(volume, "BEGIN IMMEDIATE"))
    {
        status = reserve_blob(handle, (uint64_t)handle->position + count);
        sqlite3_blob *blob = NULL;
        if (status == FVM_OK)
        {
            int result = sqlite3_blob_open(volume->db, "main", "dvm_files", "data", handle->opened.id, 1, &blob);
            if (result == SQLITE_OK)
            {
                result = sqlite3_blob_write(blob, bytes, (int)count, (int)handle->position);
                if (sqlite3_blob_close(blob) != SQLITE_OK)
                {
                    result = SQLITE_ERROR;
                }
            }
            status = result == SQLITE_OK ? FVM_OK : FVM_ERROR;
        }
        if (status == FVM_OK)
        {
            sqlite3_stmt *query = dvm_sqlite_statement(volume,
                "UPDATE dvm_files SET modified=unixepoch() WHERE id=?1", handle->opened.id);
            status = query && sqlite3_step(query) == SQLITE_DONE ? FVM_OK : FVM_ERROR;
            sqlite3_finalize(query);
        }
        status = dvm_sqlite_end(volume, status);
    }
    fvm_port_sync_unlock(volume->lock);
    if (status == FVM_OK)
    {
        handle->position += (long)count;
    }
    return status;
}


/* EN: Move the borrowed byte cursor; SEEK_END queries the current row length.
 * RU: Сдвинуть байтовый курсор; SEEK_END читает текущий размер строки. */
static FVM_Result sqlite_stream_seek(void *state, long offset, int origin, long *position)
{
    SqliteHandle *handle = state;
    if (handle->opened.directory)
    {
        return FVM_UNSUPPORTED;
    }
    if (dvm_volume_cancelled())
    {
        return FVM_ERROR;
    }
    uint64_t size = 0;
    if (origin == FVM_FILE_SEEK_END)
    {
        FVM_FileInfo info;
        FVM_Result status = sqlite_stream_info(state, &info);
        if (status != FVM_OK)
        {
            return status;
        }
        size = ((uint64_t)info.length.high << 32) | info.length.low;
    }
    return dvm_volume_seek(&handle->position, size, offset, origin, position);
}


/* EN: Transfer one owned alphabetical batch after the last published name.
 * RU: Передать очередную порцию записей по алфавиту после последнего опубликованного имени. */
static FVM_Result sqlite_stream_list(void *state, FVM_FileInfo **entries, size_t *count)
{
    SqliteHandle *handle = state;
    SqliteVolume *volume = handle->volume;
    *entries = NULL;
    *count = 0;
    if (!handle->opened.directory || handle->list_failed)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_FileInfo *batch = malloc(FVM_FS_BATCH_MAX * sizeof(*batch));
    if (!batch)
    {
        return FVM_OUT_OF_MEMORY;
    }
    fvm_port_sync_lock(volume->lock);
    sqlite3_stmt *query = dvm_sqlite_statement(volume,
        "SELECT " DVM_SQLITE_ROW " FROM dvm_files WHERE parent=?1 AND name>?2 ORDER BY name",
        handle->opened.id);
    FVM_Result status = query && sqlite3_bind_text(query, 2, handle->last, -1, SQLITE_STATIC) == SQLITE_OK ?
        FVM_OK : FVM_ERROR;
    size_t items = 0;
    while (status == FVM_OK && items < FVM_FS_BATCH_MAX && !dvm_volume_cancelled())
    {
        SqliteNode node;
        status = dvm_sqlite_row(query, &node);
        if (status == FVM_OK)
        {
            dvm_sqlite_node_info(volume, &node, &batch[items++]);
        }
    }
    sqlite3_finalize(query);
    fvm_port_sync_unlock(volume->lock);
    if (dvm_volume_cancelled())
    {
        status = FVM_ERROR;
    }
    if ((status == FVM_OK || status == FVM_NOT_FOUND) && items)
    {
        strcpy(handle->last, batch[items - 1].name);
        *count = items;
        *entries = batch;
        return FVM_OK;
    }
    free(batch);
    handle->list_failed = status != FVM_NOT_FOUND;
    return handle->list_failed ? status : FVM_OK;
}


/* EN: Invalidate a borrowed list cursor after failed caller publication.
 * RU: Аннулировать курсор списка после сбоя публикации вызывающим. */
static void sqlite_abort_list(void *state)
{
    SqliteHandle *handle = state;
    handle->list_failed = 1;
}


/* EN: Consume the handle; its provider retains the database until this callback returns.
 * RU: Освободить дескриптор; провайдер удерживает базу до выхода из callback. */
static void sqlite_stream_close(void *state)
{
    free(state);
}

const DVM_VfsOps dvm_sqlite_stream_ops = {
    .info = sqlite_stream_info, .read = sqlite_stream_read, .write = sqlite_stream_write,
    .seek = sqlite_stream_seek, .list = sqlite_stream_list, .close = sqlite_stream_close,
    .abort_list = sqlite_abort_list,
};
