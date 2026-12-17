/* Copyright (c) 2026 bhgv
 * EN: Poll one mounted Loader stream without waiting on the VM owner.
 * RU: Опрашивать поток Loader из смонтированной VFS без ожидания у владельца VM.
 */
#include "movie_load.h"
#include "client.h"
#include <stdlib.h>
#include <string.h>
#ifdef STYXRPC_HAS_VFS_STREAM
#include "styxrpc/vfs_stream.h"
#endif


/* EN: Hold the source's open fid and its announced encoded length through completion.
 * RU: Удерживать открытый fid и объявленную длину источника до завершения. */
typedef struct MovieStream
{
#ifdef STYXRPC_HAS_VFS_STREAM
    StyxRpcVfsStream *async;             /* Owned polled native lease, or NULL with the synchronous fallback. */
#endif
    StyxRpcVfsFile *file;                /* Owned opened fid. */
    char path[FVM_STYXRPC_MOVIE_PATH];   /* Canonical absolute path, shared with the VM. */
    size_t size;                        /* Encoded length established by stat on file. */
} MovieStream;


#ifdef STYXRPC_HAS_VFS_STREAM
/* EN: Translate a confirmed native stream outcome for the owning Loader.
 * RU: Перевести результат нативного потока для Loader-владельца. */
static FVM_Result stream_status(StyxRpcStreamResult result)
{
    switch (result)
    {
    case STYXRPC_STREAM_OK: return FVM_OK;
    case STYXRPC_STREAM_PENDING: return FVM_SWF_STREAM_PENDING;
    case STYXRPC_STREAM_UNSUPPORTED: return FVM_UNSUPPORTED;
    case STYXRPC_STREAM_NOT_FOUND: return FVM_NOT_FOUND;
    case STYXRPC_STREAM_INVALID: return FVM_INVALID_ARGUMENT;
    case STYXRPC_STREAM_NO_MEMORY: return FVM_OUT_OF_MEMORY;
    default: return FVM_ERROR;
    }
}


/* EN: Poll the retained stream's exact encoded extent without waiting for VFS.
 * RU: Опросить точную записанную длину удерживаемого потока без ожидания VFS. */
static FVM_Result poll_movie_size(void *state, size_t *size)
{
    MovieStream *stream = state;
    return stream_status(styxrpc_vfs_stream_poll_size(stream->async, size));
}
#endif


/* EN: Queue cleanup of the held fid and release provider state on the VM owner.
 * RU: Поставить закрытие fid в очередь и освободить состояние у владельца VM. */
static void release_movie_stream(void *state)
{
    MovieStream *stream = state;
#ifdef STYXRPC_HAS_VFS_STREAM
    styxrpc_vfs_stream_close(stream->async);
#endif
    if (stream->file)
    {
        styxrpc_vfs_close(stream->file, 1);
    }
    free(stream);
}


/* EN: Confirm the open fid's declared end, including an empty file.
 * RU: Подтвердить объявленный конец открытого файла, включая пустой. */
static int movie_stream_eof(StyxRpcVfsFile *file, size_t size)
{
    unsigned char extra;
    StyxTransfer tail;
    styxclientread(file, size, &extra, sizeof(extra), &tail);
    return tail.success && !tail.count;
}


/* EN: Read one native Styx chunk at offset into bytes, which holds capacity
 * bytes. The opened fid in state bounds the request to its effective iounit.
 * On success report the confirmed count in used. Probe EOF after the final
 * chunk to confirm the announced length. Only the synchronous fallback can
 * wait for I/O on the VM owner.
 * RU: Прочитать одну порцию Styx со смещения offset в bytes ёмкостью capacity.
 * Открытый fid в state ограничивает запрос своим действующим iounit. При успехе
 * записать подтверждённое число байтов в used. После последней порции проверить
 * конец файла на объявленной длине. У владельца VM ждать ответа может только
 * синхронный путь совместимости. */
static FVM_Result read_movie_chunk(void *state, size_t offset, void *bytes, size_t capacity, size_t *used)
{
    MovieStream *stream = state;
    StyxTransfer chunk;
#ifdef STYXRPC_HAS_VFS_STREAM
    if (stream->async)
    {
        return stream_status(styxrpc_vfs_stream_read(stream->async, offset, bytes, capacity, used));
    }
#endif
    styxclientread(stream->file, offset, bytes, capacity, &chunk);
    if (!chunk.success)
    {
        return FVM_ERROR;
    }
    if (chunk.count == stream->size - offset && !movie_stream_eof(stream->file, stream->size))
    {
        return FVM_ERROR;
    }
    *used = chunk.count;
    return FVM_OK;
}


/* EN/RU: See movie_load.h. / См. movie_load.h. */
FVM_Result fvm_styxrpc_movie_stream(const char *base, const char *reference, FVM_SWFLibraryStream *out,
                                    void *state)
{
    FVM_StyxRpcMovies *movies = state;
    FVM_Value origin;
    char path[FVM_STYXRPC_MOVIE_PATH];
    StyxRpcFileInfo info;
    MovieStream *stream;
#ifdef STYXRPC_HAS_VFS_STREAM
    StyxRpcStreamResult admission;
#endif
    FVM_Result result = fvm_value_string(&origin, base);
    if (result != FVM_OK || !fvm_styxrpc_movie_resolve(&origin, reference, strlen(reference), path))
    {
        return result == FVM_OK ? FVM_INVALID_ARGUMENT : result;
    }
    if (fvm_playback_project_asset(movies->project, path))
    {
        return FVM_UNSUPPORTED;
    }
    stream = calloc(1, sizeof(*stream));
    if (!stream)
    {
        return FVM_OUT_OF_MEMORY;
    }
    out->state = stream;
    out->release = release_movie_stream;
    strcpy(stream->path, path);
    out->location = stream->path;
    out->read = read_movie_chunk;
#ifdef STYXRPC_HAS_VFS_STREAM
    admission = styxrpc_vfs_stream_open(movies->session, path + 1, movies->limit, &stream->async);
    if (admission != STYXRPC_STREAM_UNSUPPORTED)
    {
        out->poll_size = poll_movie_size;
        return stream_status(admission);
    }
#endif
    if (styxrpc_vfs_open(movies->session, path + 1, STYXRPC_FILE_READ, &stream->file) != STYXRPC_IO_OK)
    {
        return FVM_NOT_FOUND;
    }
    if (styxrpc_vfs_file_stat(stream->file, &info) != STYXRPC_IO_OK || info.directory ||
        info.length > movies->limit)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!info.length && !movie_stream_eof(stream->file, 0))
    {
        return FVM_ERROR;
    }
    stream->size = (size_t)info.length;
    out->size = stream->size;
    return FVM_OK;
}
