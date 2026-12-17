/* Copyright (c) 2026 bhgv
 * EN: Own a VFS stream on a detached native worker and publish confirmed prefixes.
 * RU: Удерживать поток VFS в отделённом работнике и выдавать подтверждённые префиксы.
 */
#include "styxrpc/vfs_stream.h"
#include "vfs_client_internal.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#define STREAM_WORKER_LIMIT 128U /* Includes cancelled workers until native retirement. */

static pthread_mutex_t worker_lock = PTHREAD_MUTEX_INITIALIZER; /* Serializes only worker accounting. */
static unsigned workers; /* Number of admitted native stream workers. */

struct StyxRpcVfsStream
{
    pthread_mutex_t lock;           /* Protects the caller/worker handoff and lifetime flags. */
    pthread_cond_t available;       /* Wakes the worker for one request or cancellation. */
    StyxClient *session;            /* Retained by worker through fid retirement. */
    char path[STYXRPC_VFS_PATH_MAX + 1U]; /* Copied visible relative path. */
    void *history;                  /* Copied traversal history, if the wire profile needs it. */
    size_t history_size;            /* Size of the serialized history. */
    size_t limit;                   /* Maximum admitted file extent, in bytes. */
    size_t size;                    /* Advertised file extent, published after stat. */
    size_t unit;                    /* Effective one-request data window, immutable after open. */
    size_t offset;                  /* Prefix collected by the polling caller. */
    size_t requested;               /* Requested bytes while one read is pending. */
    size_t ready;                   /* Confirmed bytes available for the polling caller. */
    size_t allocated;               /* Scratch capacity, changed only by the worker. */
    unsigned char *buffer;          /* Scratch owned by worker until a reply becomes ready. */
    StyxRpcStreamResult status;     /* Pending open, open success or sticky terminal error. */
    int closing;                    /* Caller consumed its reference and requested retirement. */
    int finished;                   /* Worker retired, leaving only the caller reference. */
};


/* EN: Reserve a process-wide worker slot without waiting for another stream.
 * RU: Занять место работника в процессе без ожидания другого потока. */
static int reserve_worker(void)
{
    pthread_mutex_lock(&worker_lock);
    const int available = workers < STREAM_WORKER_LIMIT;
    if (available)
    {
        ++workers;
    }
    pthread_mutex_unlock(&worker_lock);
    return available;
}


/* EN: Return one worker slot after its transport work has retired.
 * RU: Вернуть место работника после завершения его протокольных действий. */
static void release_worker(void)
{
    pthread_mutex_lock(&worker_lock);
    --workers;
    pthread_mutex_unlock(&worker_lock);
}


/* EN: Free the state after both owners have left; no live session is held here.
 * RU: Освободить состояние после ухода обоих владельцев. Сессия здесь не удерживается. */
static void destroy_stream(StyxRpcVfsStream *stream)
{
    pthread_cond_destroy(&stream->available);
    pthread_mutex_destroy(&stream->lock);
    free(stream->history);
    free(stream->buffer);
    free(stream);
}


/* EN: Report sticky caller cancellation when existing VFS waits poll opaque.
 * RU: Сообщить о состоявшейся отмене при опросе opaque ожиданием VFS. */
static int stopped(void *opaque)
{
    StyxRpcVfsStream *stream = opaque;
    pthread_mutex_lock(&stream->lock);
    const int closing = stream->closing;
    pthread_mutex_unlock(&stream->lock);
    return closing;
}


/* EN: Confirm the declared end on the same fid, including an empty file.
 * RU: Подтвердить объявленный конец тем же дескриптором, включая пустой файл. */
static int at_eof(StyxRpcVfsStream *stream, StyxRpcVfsFile *file, size_t offset)
{
    unsigned char extra;
    StyxTransfer tail;
    styxclientreaduntil(file, offset, &extra, sizeof(extra), stopped, stream, &tail);
    return tail.success && !tail.count;
}


/* EN: Load the exact path and validate the stat of its open fid. Worker
 * owns file on both success and failure; publish size/unit only on success.
 * RU: Открыть точный путь и проверить метаданные открытого fid. Работник
 * владеет file при любом исходе. Выдать размер и порцию только при успехе. */
static StyxRpcStreamResult open_file(StyxRpcVfsStream *stream, StyxRpcVfsFile **file,
    size_t *size, size_t *unit)
{
    if (styxrpc_vfs_open_until(stream->session, stream->path, STYXRPC_FILE_READ, file,
        stopped, stream) != STYXRPC_IO_OK)
    {
        return STYXRPC_STREAM_NOT_FOUND;
    }
    StyxRpcFileInfo info;
    if (styxrpc_vfs_file_stat_until(*file, &info, stopped, stream) != STYXRPC_IO_OK)
    {
        return STYXRPC_STREAM_ERROR;
    }
    if (info.directory || info.length > stream->limit || info.length > STYXRPC_VFS_OFFSET_MAX)
    {
        return STYXRPC_STREAM_INVALID;
    }
    if (!info.length && !at_eof(stream, *file, 0))
    {
        return STYXRPC_STREAM_ERROR;
    }
    *size = (size_t)info.length;
    *unit = styxclientfidiounit(*file);
    return *unit ? STYXRPC_STREAM_OK : STYXRPC_STREAM_ERROR;
}


/* EN: Read one acknowledged chunk for stream into worker storage. At the final
 * position verify EOF on the same file before publishing used. offset and
 * requested are copied from the caller handoff under the stream lock.
 * RU: Прочитать одну подтверждённую порцию в буфер работника. Перед выдачей
 * used проверить EOF того же файла на последней позиции. offset и requested
 * скопированы при передаче под замком потока. */
static StyxRpcStreamResult read_chunk(StyxRpcVfsStream *stream, StyxRpcVfsFile *file,
    size_t offset, size_t requested, size_t *used)
{
    if (requested > stream->allocated)
    {
        unsigned char *buffer = realloc(stream->buffer, requested);
        if (!buffer)
        {
            return STYXRPC_STREAM_NO_MEMORY;
        }
        stream->buffer = buffer;
        stream->allocated = requested;
    }
    StyxTransfer reply;
    styxclientreaduntil(file, offset, stream->buffer, requested, stopped, stream, &reply);
    if (!reply.success || !reply.count)
    {
        return STYXRPC_STREAM_ERROR;
    }
    if (reply.count == stream->size - offset && !at_eof(stream, file, stream->size))
    {
        return STYXRPC_STREAM_ERROR;
    }
    *used = reply.count;
    return STYXRPC_STREAM_OK;
}


/* EN: Service one requested chunk at a time until close, EOF or failure.
 * Keep the stream lock around the handoff only. The caller collects copies.
 * RU: Обслуживать по одной порции до отмены, EOF или ошибки. Держать замок
 * только на время передачи состояния. Вызывающий получает копии байтов. */
static void serve_reads(StyxRpcVfsStream *stream, StyxRpcVfsFile *file)
{
    while (!stream->closing && stream->status == STYXRPC_STREAM_OK && stream->size)
    {
        if (!stream->requested)
        {
            pthread_cond_wait(&stream->available, &stream->lock);
            continue;
        }
        const size_t offset = stream->offset;
        const size_t requested = stream->requested;
        pthread_mutex_unlock(&stream->lock);
        size_t used = 0;
        const StyxRpcStreamResult status = read_chunk(stream, file, offset, requested, &used);
        pthread_mutex_lock(&stream->lock);
        stream->status = status;
        stream->requested = 0;
        stream->ready = used;
        if (used == stream->size - offset)
        {
            return;
        }
    }
}


/* EN: Own opaque's client/cleanup, replay copied traversal history on this
 * thread, and release the stream when both owners have retired.
 * RU: Удерживать клиент и очистку opaque, восстановить историю обхода в
 * этом потоке и освободить состояние после ухода обоих владельцев. */
static void *stream_worker(void *opaque)
{
    StyxRpcVfsStream *stream = opaque;
    WalkScope history = {0};
    StyxRpcVfsFile *file = NULL;
    size_t size = 0;
    size_t unit = 0;
    const int entered = stream->history && walk_import(&history, stream->history, stream->history_size) == WALK_OK;
    const StyxRpcStreamResult status = stream->history && !entered ? STYXRPC_STREAM_ERROR :
        open_file(stream, &file, &size, &unit);
    pthread_mutex_lock(&stream->lock);
    stream->size = size;
    stream->unit = unit;
    stream->status = status;
    serve_reads(stream, file);
    pthread_mutex_unlock(&stream->lock);
    styxrpc_vfs_close(file, 0);
    styxclientfree(stream->session);
    if (entered)
    {
        walk_leave(&history);
    }
    pthread_mutex_lock(&stream->lock);
    stream->finished = 1;
    const int retire = stream->closing;
    pthread_mutex_unlock(&stream->lock);
    if (retire)
    {
        destroy_stream(stream);
    }
    release_worker();
    return NULL;
}


/* EN: Save serializable caller history for a negotiated traversal session.
 * For a raw session the worker sends the ordinary 9P frames without history.
 * RU: Сохранить сериализуемую историю вызывающего для согласованного обхода.
 * В обычной сессии работник отправляет кадры 9P без истории. */
static StyxRpcStreamResult copy_history(StyxRpcVfsStream *stream)
{
    WalkEntity root;
    if (!walk_depth() || !styxclientwalktarget(stream->session, &root))
    {
        return STYXRPC_STREAM_OK;
    }
    const size_t capacity = walk_export_size();
    if (!capacity)
    {
        return STYXRPC_STREAM_INVALID;
    }
    stream->history = malloc(capacity);
    if (!stream->history)
    {
        return STYXRPC_STREAM_NO_MEMORY;
    }
    return walk_export(stream->history, capacity, &stream->history_size) ? STYXRPC_STREAM_OK : STYXRPC_STREAM_INVALID;
}


/* EN: Retain the mounted session and start one detached worker for stream.
 * Return success only if that worker assumed the native references and quota.
 * RU: Удержать смонтированную сессию и запустить отделённого работника stream.
 * Успех означает, что он принял нативные ссылки и место работника. */
static int start_worker(StyxRpcVfsStream *stream)
{
    pthread_attr_t attributes;
    if (pthread_attr_init(&attributes))
    {
        return 0;
    }
    int started = 0;
    if (!pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED) && reserve_worker())
    {
        if (styxclientretain(stream->session))
        {
            pthread_t thread;
            started = !pthread_create(&thread, &attributes, stream_worker, stream);
            if (!started)
            {
                styxclientfree(stream->session);
            }
        }
        if (!started)
        {
            release_worker();
        }
    }
    pthread_attr_destroy(&attributes);
    return started;
}


/* EN/RU: See vfs_stream.h. / См. vfs_stream.h. */
StyxRpcStreamResult styxrpc_vfs_stream_open(StyxClient *session, const char *relative,
    size_t limit, StyxRpcVfsStream **out)
{
    if (!session || !out || !limit || !styxrpc_vfs_visible_path(relative))
    {
        return STYXRPC_STREAM_INVALID;
    }
    StyxRpcVfsStream *stream = calloc(1, sizeof(*stream));
    if (!stream || pthread_mutex_init(&stream->lock, NULL))
    {
        free(stream);
        return STYXRPC_STREAM_NO_MEMORY;
    }
    if (pthread_cond_init(&stream->available, NULL))
    {
        pthread_mutex_destroy(&stream->lock);
        free(stream);
        return STYXRPC_STREAM_NO_MEMORY;
    }
    stream->session = session;
    strcpy(stream->path, relative);
    stream->limit = limit;
    stream->status = STYXRPC_STREAM_PENDING;
    StyxRpcStreamResult status = copy_history(stream);
    if (status == STYXRPC_STREAM_OK && !start_worker(stream))
    {
        status = STYXRPC_STREAM_NO_MEMORY;
    }
    if (status == STYXRPC_STREAM_OK)
    {
        *out = stream;
    }
    else
    {
        destroy_stream(stream);
    }
    return status;
}


/* EN/RU: See vfs_stream.h. / См. vfs_stream.h. */
StyxRpcStreamResult styxrpc_vfs_stream_poll_size(StyxRpcVfsStream *stream, size_t *size)
{
    if (!stream || !size)
    {
        return STYXRPC_STREAM_INVALID;
    }
    pthread_mutex_lock(&stream->lock);
    const StyxRpcStreamResult status = stream->status;
    if (status == STYXRPC_STREAM_OK)
    {
        *size = stream->size;
    }
    pthread_mutex_unlock(&stream->lock);
    return status;
}


/* EN/RU: See vfs_stream.h. / См. vfs_stream.h. */
StyxRpcStreamResult styxrpc_vfs_stream_read(StyxRpcVfsStream *stream, size_t offset,
    void *bytes, size_t capacity, size_t *used)
{
    if (!stream || !used || (!bytes && capacity))
    {
        return STYXRPC_STREAM_INVALID;
    }
    pthread_mutex_lock(&stream->lock);
    StyxRpcStreamResult status = stream->status;
    if (status == STYXRPC_STREAM_OK)
    {
        if (offset != stream->offset || (offset < stream->size && !capacity) || capacity < stream->ready)
        {
            status = STYXRPC_STREAM_INVALID;
        }
        else if (stream->ready)
        {
            memcpy(bytes, stream->buffer, stream->ready);
            stream->offset += stream->ready;
            *used = stream->ready;
            stream->ready = 0;
        }
        else if (offset == stream->size)
        {
            *used = 0;
        }
        else
        {
            if (!stream->requested)
            {
                const size_t remaining = stream->size - offset;
                const size_t window = capacity < stream->unit ? capacity : stream->unit;
                stream->requested = window < remaining ? window : remaining;
                pthread_cond_signal(&stream->available);
            }
            status = STYXRPC_STREAM_PENDING;
        }
    }
    pthread_mutex_unlock(&stream->lock);
    return status;
}


/* EN/RU: See vfs_stream.h. / См. vfs_stream.h. */
void styxrpc_vfs_stream_close(StyxRpcVfsStream *stream)
{
    if (stream)
    {
        pthread_mutex_lock(&stream->lock);
        stream->closing = 1;
        const int retired = stream->finished;
        pthread_cond_signal(&stream->available);
        pthread_mutex_unlock(&stream->lock);
        if (retired)
        {
            destroy_stream(stream);
        }
    }
}
