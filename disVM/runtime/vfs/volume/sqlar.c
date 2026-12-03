/* Copyright (c) 2026 bhgv
 * EN: Expose standard SQLite Archive (SQLar) files as a read-only tree.
 * RU: Открывать стандартные архивы SQLite (SQLar) как дерево только для чтения.
 */
#include "sqlite_volume.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <zlib.h>

typedef struct SqlarFile
{
    SqliteVolume *volume; /* Borrowed under the open handle's pinned provider. */
    sqlite3_blob *blob; /* Owned BLOB on the held SQLite read transaction. */
    z_stream codec; /* Initialized only for compressed members. */
    long decoded; /* Next logical offset for the compressed stream. */
    int stored; /* Length of the raw or compressed BLOB. */
    int consumed; /* Position of the next compressed input buffer. */
    int compressed; /* True when stored bytes are smaller than the logical file. */
    unsigned char input[16384]; /* Input retained across bounded inflate calls. */
} SqlarFile;


/* EN: Consume the owned member BLOB and decoder.
 * RU: Освободить BLOB и декодер открытого файла архива. */
static void sqlar_close(void *state)
{
    SqlarFile *file = state;
    if (file->compressed)
    {
        inflateEnd(&file->codec);
    }
    fvm_port_sync_lock(file->volume->lock);
    sqlite3_blob_close(file->blob);
    fvm_port_sync_unlock(file->volume->lock);
    free(file);
}


/* EN: Bind an independent reader to a member of the immutable database snapshot.
 * RU: Открыть отдельный курсор файла неизменяемого снимка базы. */
static void *sqlar_open(void *state, const DVM_VolumeEntry *entry)
{
    SqliteVolume *volume = state;
    SqlarFile *file = calloc(1, sizeof(*file));
    if (!file)
    {
        return NULL;
    }
    file->volume = volume;
    fvm_port_sync_lock(volume->lock);
    int status = dvm_volume_cancelled() ? SQLITE_INTERRUPT :
        sqlite3_blob_open(volume->db, "main", "sqlar", "data", (sqlite3_int64)entry->ordinal, 0, &file->blob);
    if (status == SQLITE_OK)
    {
        file->stored = sqlite3_blob_bytes(file->blob);
    }
    fvm_port_sync_unlock(volume->lock);
    if (status != SQLITE_OK || (uint64_t)file->stored > entry->size)
    {
        sqlar_close(file);
        return NULL;
    }
    if ((uint64_t)file->stored < entry->size)
    {
        if (inflateInit(&file->codec) != Z_OK)
        {
            sqlar_close(file);
            return NULL;
        }
        file->compressed = 1;
    }
    return file;
}


/* EN: Read a bounded slice from the borrowed BLOB on the shared SQLite connection.
 * RU: Прочитать ограниченный срез BLOB через общее соединение SQLite. */
static FVM_Result read_blob(SqlarFile *file, int offset, void *bytes, int count)
{
    fvm_port_sync_lock(file->volume->lock);
    int status = dvm_volume_cancelled() ? SQLITE_INTERRUPT : sqlite3_blob_read(file->blob, bytes, count, offset);
    fvm_port_sync_unlock(file->volume->lock);
    return status == SQLITE_OK ? FVM_OK : FVM_ERROR;
}


/* EN: Decode at most count bytes from the current offset without allocating an unpacked member.
 * RU: Распаковать не более count байтов с текущего смещения без выделения памяти под весь файл. */
static FVM_Result decode(SqlarFile *file, void *bytes, size_t count, size_t *received)
{
    z_stream *codec = &file->codec;
    codec->next_out = bytes;
    codec->avail_out = (uInt)count;
    FVM_Result status = FVM_OK;
    while (codec->avail_out)
    {
        if (dvm_volume_cancelled())
        {
            status = FVM_ERROR;
            break;
        }
        if (!codec->avail_in && file->consumed < file->stored)
        {
            int length = file->stored - file->consumed;
            if ((size_t)length > sizeof(file->input))
            {
                length = sizeof(file->input);
            }
            status = read_blob(file, file->consumed, file->input, length);
            if (status != FVM_OK)
            {
                break;
            }
            file->consumed += length;
            codec->next_in = file->input;
            codec->avail_in = (uInt)length;
        }
        int result = inflate(codec, Z_NO_FLUSH);
        if (result != Z_OK)
        {
            status = (result == Z_STREAM_END && !codec->avail_out) ? FVM_OK : FVM_ERROR;
            break;
        }
    }
    *received = count - codec->avail_out;
    file->decoded += (long)*received;
    return status;
}


/* EN: Read a bounded logical range; backwards seeks restart only the current member decoder.
 * RU: Прочитать ограниченный диапазон; обратный seek перезапускает лишь декодер этого файла. */
static FVM_Result sqlar_read(void *state, long position, void *bytes, size_t count, size_t *received)
{
    SqlarFile *file = state;
    *received = 0;
    if (!file->compressed)
    {
        FVM_Result status = read_blob(file, (int)position, bytes, (int)count);
        *received = status == FVM_OK ? count : 0;
        return status;
    }
    if (position < file->decoded)
    {
        if (inflateReset(&file->codec) != Z_OK)
        {
            return FVM_ERROR;
        }
        file->codec.avail_in = 0;
        file->decoded = file->consumed = 0;
    }
    unsigned char discard[8192];
    while (file->decoded < position)
    {
        size_t gap = (size_t)(position - file->decoded), skipped;
        FVM_Result status = decode(file, discard, gap < sizeof(discard) ? gap : sizeof(discard), &skipped);
        if (status != FVM_OK)
        {
            return status;
        }
    }
    return decode(file, bytes, count, received);
}


/* EN: End the snapshot and release the owned volume reference after all BLOB handles retire.
 * RU: Завершить снимок и снять ссылку на том после закрытия всех BLOB. */
static void sqlar_destroy(void *state)
{
    dvm_sqlite_release(state);
}


/* EN: Build the tree from SQLar metadata; skip links and require canonical UTF-8 paths.
 * RU: Построить дерево из метаданных SQLar; пропустить ссылки, требовать канонические пути UTF-8. */
static int index_sqlar(DVM_VolumeTree *tree)
{
    SqliteVolume *volume = tree->state;
    sqlite3_stmt *rows = NULL;
    static const char sql[] = "SELECT rowid, name, mode, mtime, sz, length(data), typeof(data) FROM sqlar";
    if (sqlite3_prepare_v2(volume->db, sql, -1, &rows, NULL) != SQLITE_OK)
    {
        return 0;
    }
    int result;
    while ((result = sqlite3_step(rows)) == SQLITE_ROW)
    {
        sqlite3_int64 size = sqlite3_column_int64(rows, 4);
        unsigned mode = (unsigned)sqlite3_column_int64(rows, 2);
        unsigned type = mode & S_IFMT;
        if (size < 0 || (type && type != S_IFDIR && type != S_IFREG))
        {
            continue;
        }
        const char *name = (const char *)sqlite3_column_text(rows, 1);
        sqlite3_int64 id = sqlite3_column_int64(rows, 0);
        sqlite3_int64 stored = sqlite3_column_int64(rows, 5);
        int directory = sqlite3_column_type(rows, 5) == SQLITE_NULL;
        const char *storage = (const char *)sqlite3_column_text(rows, 6);
        char path[DVM_NS_PATH_LIMIT];
        if (!name || strlen(name) != (size_t)sqlite3_column_bytes(rows, 1) ||
            !dvm_volume_path(name, path) || size > LONG_MAX || id < 1 ||
            (directory ? size != 0 || type == S_IFREG : !storage || strcmp(storage, "blob") ||
                type == S_IFDIR || stored < 0 || stored > size || (size && !stored)) ||
            !dvm_volume_tree_add(tree, path, (uint64_t)size, (uint64_t)sqlite3_column_int64(rows, 3),
                mode, directory, (size_t)id))
        {
            result = SQLITE_ERROR;
            break;
        }
    }
    sqlite3_finalize(rows);
    return result == SQLITE_DONE;
}


/* EN: Consume the given volume reference; publish a SQLar snapshot or return NULL.
 * RU: Принять владение ссылкой на том; опубликовать снимок SQLar либо вернуть NULL. */
DVM_Provider *dvm_sqlar_provider(SqliteVolume *volume)
{
    static const DVM_VolumeReader reader = {
        .open = sqlar_open, .read = sqlar_read, .close = sqlar_close, .destroy = sqlar_destroy,
    };
    DVM_VolumeTree *tree = dvm_volume_tree_new(&reader, volume);
    if (!tree)
    {
        dvm_sqlite_release(volume);
        return NULL;
    }
    DVM_Provider *provider = NULL;
    if (dvm_sqlite_exec(volume, "BEGIN") && index_sqlar(tree))
    {
        provider = dvm_volume_tree_publish(tree, volume->local_code);
    }
    if (!provider)
    {
        dvm_volume_tree_destroy(tree);
    }
    return provider;
}
