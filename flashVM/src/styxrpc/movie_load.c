/* Copyright (c) 2026 bhgv
 * EN: Resolve movie paths and replace clips at the owner safe point through the held Styx session.
 * RU: Разрешение путей и замена клипов в безопасной точке владельца через сессию Styx.
 */
#include "movie_load.h"
#include "client.h"
#include "flashvm/gc.h"
#include "flashvm/movieclip.h"
#include <stdlib.h>
#include <string.h>


/* EN: Append one literal component or resolve dot navigation without crossing the attach root.
 * RU: Дописать буквальный компонент либо обработать точки в пределах корня сессии. */
static int add_component(char *path, size_t *used, const char *name, size_t size)
{
    if (!size || (size == sizeof(".prog") - 1 && !memcmp(name, ".prog", size)))
    {
        return 0;
    }
    if (size == 1 && name[0] == '.')
    {
        return 1;
    }
    if (size == 2 && name[0] == '.' && name[1] == '.')
    {
        if (*used == 1)
        {
            return 0;
        }
        do
        {
            --*used;
        } while (*used > 1 && path[*used] != '/');
        return 1;
    }
    if (size >= FVM_STYXRPC_MOVIE_PATH - *used - (*used > 1))
    {
        return 0;
    }
    if (*used > 1)
    {
        path[(*used)++] = '/';
    }
    memcpy(path + *used, name, size);
    *used += size;
    return 1;
}


/* EN: Build a canonical absolute VFS filename from counted data and an inherited file source.
 * RU: Собрать канонический абсолютный путь VFS из строки с длиной и источника клипа. */
static int resolve(const FVM_Value *base, const char *reference, size_t size, char *path)
{
    size_t used = 1;
    size_t first, i;
    if (!reference || !size || size >= FVM_STYXRPC_MOVIE_PATH || reference[size - 1] == '/')
    {
        return 0;
    }
    path[0] = '/';
    if (reference[0] != '/')
    {
        size_t directory = fvm_value_string_size(base);
        if (!directory || directory >= FVM_STYXRPC_MOVIE_PATH || base->string[0] != '/')
        {
            return 0;
        }
        while (base->string[directory - 1] != '/')
        {
            --directory;
        }
        used = directory > 1 ? directory - 1 : 1;
        memcpy(path, base->string, used);
    }
    first = reference[0] == '/' ? 1 : 0;
    for (i = first; i < size; ++i)
    {
        char byte = reference[i];
        if (!byte || byte == ':' || byte == '\\' || byte == '?' || byte == '#')
        {
            return 0;
        }
        if (byte == '/')
        {
            if (!add_component(path, &used, reference + first, i - first))
            {
                return 0;
            }
            first = i + 1;
        }
    }
    if (!add_component(path, &used, reference + first, size - first) || used == 1)
    {
        return 0;
    }
    path[used] = 0;
    return 1;
}


/* EN/RU: See movie_load.h. / См. movie_load.h. */
int fvm_styxrpc_movie_path_canonical(const char *path, size_t length)
{
    char canonical[FVM_STYXRPC_MOVIE_PATH];
    return length && path[0] == '/' && resolve(NULL, path, length, canonical) &&
        strlen(canonical) == length && !memcmp(canonical, path, length);
}


/* EN/RU: See movie_load.h. / См. movie_load.h. */
FVM_Result fvm_styxrpc_movie_reject(FVM_StyxRpcMovies *movies, FVM_Result result)
{
    ++movies->failed;
    movies->last = result;
    return FVM_OK;
}


/* [GC:] EN/RU: See movie_load.h. / См. movie_load.h. */
FVM_Result fvm_styxrpc_movie_queue(FVM_StyxRpcMovies *movies, FVM_Object *origin, FVM_Object *target,
    const char *reference, size_t length)
{
    FVM_Value source;
    FVM_StyxRpcMovieRequest *request;
    FVM_Result status;
    int attached = 0;
    if (movies->pending == FVM_STYXRPC_MOVIE_QUEUE)
    {
        return fvm_styxrpc_movie_reject(movies, FVM_UNSUPPORTED);
    }
    status = fvm_movieclip_attached_to(movies->context, target, movies->root, &attached);
    if (status != FVM_OK || !attached)
    {
        return fvm_styxrpc_movie_reject(movies, FVM_NOT_FOUND);
    }
    request = movies->queue + movies->pending;
    status = fvm_movieclip_get_source(movies->context, origin, &source);
    if (status != FVM_OK || !resolve(&source, reference, length, request->path))
    {
        return fvm_styxrpc_movie_reject(movies, status == FVM_OK ? FVM_INVALID_ARGUMENT : status);
    }
    status = fvm_gc_pin(movies->context, target);
    if (status != FVM_OK)
    {
        return status;
    }
    request->target = target;
    ++movies->pending;
    return FVM_OK;
}


/* EN: Read length bytes into caller's buffer and confirm EOF on the held fid.
 * Poll optional stop(state) throughout. Return an error for an incomplete extent.
 * RU: Прочитать length байтов в буфер вызывающего и подтвердить EOF на fid.
 * Проверять необязательный stop(state). Вернуть ошибку при неполном чтении. */
static FVM_Result read_extent(StyxRpcVfsFile *file, unsigned char *bytes, size_t length,
    StyxRpcVfsStop stop, void *state)
{
    size_t offset = 0, received;
    unsigned char extra;
    while (offset < length)
    {
        size_t chunk = length - offset;
        if (chunk > STYXRPC_VFS_TRANSFER_MAX)
        {
            chunk = STYXRPC_VFS_TRANSFER_MAX;
        }
        if (styxrpc_vfs_file_read_until(file, offset, bytes + offset, chunk, &received, stop, state) != STYXRPC_IO_OK ||
            received != chunk)
        {
            return FVM_ERROR;
        }
        offset += received;
    }
    return styxrpc_vfs_file_read_until(file, offset, &extra, sizeof(extra), &received, stop, state) == STYXRPC_IO_OK && !received
        ? FVM_OK : FVM_ERROR;
}


/* EN: Verify a held fid's length, then allocate and fill out up to limit bytes.
 * Honor allow_empty and optional stop(state). Only a success publishes a buffer.
 * RU: Проверить длину на удерживаемом fid, выделить и заполнить out до limit байт.
 * Учитывать allow_empty и stop(state). Буфер передаётся только при успехе. */
static FVM_Result read_open_asset(StyxRpcVfsFile *file, size_t limit, unsigned char **out, size_t *length,
    int allow_empty, StyxRpcVfsStop stop, void *state)
{
    StyxRpcFileInfo info;
    *out = NULL;
    *length = 0;
    if (styxrpc_vfs_file_stat_until(file, &info, stop, state) != STYXRPC_IO_OK || info.directory)
    {
        return FVM_ERROR;
    }
    if ((!info.length && !allow_empty) || info.length > limit)
    {
        return info.length ? FVM_UNSUPPORTED : FVM_INVALID_ARGUMENT;
    }
    {
        unsigned char *bytes = malloc(info.length ? (size_t)info.length : 1U);
        FVM_Result result = bytes ? read_extent(file, bytes, (size_t)info.length, stop, state) : FVM_OUT_OF_MEMORY;
        if (result != FVM_OK)
        {
            free(bytes);
            return result;
        }
        *out = bytes;
        *length = (size_t)info.length;
    }
    return FVM_OK;
}


/* EN/RU: See movie_load.h. / См. movie_load.h. */
FVM_Result fvm_styxrpc_read_open_asset(StyxRpcVfsFile *file, size_t limit, unsigned char **out, size_t *length)
{
    return read_open_asset(file, limit, out, length, 0, NULL, NULL);
}


/* EN/RU: See movie_load.h. / См. movie_load.h. */
FVM_Result fvm_styxrpc_read_asset_until(struct StyxClient *session, const char *path, size_t limit,
    unsigned char **out, size_t *length, int allow_empty, StyxRpcVfsStop stop, void *state)
{
    StyxRpcVfsFile *file = NULL;
    FVM_Result result;
    *out = NULL;
    *length = 0;
    if (styxrpc_vfs_open_until(session, path, STYXRPC_FILE_READ, &file, stop, state) != STYXRPC_IO_OK)
    {
        return FVM_NOT_FOUND;
    }
    result = read_open_asset(file, limit, out, length, allow_empty, stop, state);
    styxrpc_vfs_close(file, stop && stop(state));
    return result;
}


/* EN/RU: See movie_load.h. / См. movie_load.h. */
FVM_Result fvm_styxrpc_read_asset(struct StyxClient *session, const char *path, size_t limit,
    unsigned char **out, size_t *length)
{
    return fvm_styxrpc_read_asset_until(session, path, limit, out, length, 0, NULL, NULL);
}


/* EN: Retain both the canonical path and optional owned bytes for an SWF lease.
 * RU: Удерживать канонический путь и при необходимости байты заимствованного SWF. */
typedef struct MovieSource
{
    unsigned char *owned;               /* VFS bytes allocated by read_asset if applicable. */
    char path[FVM_STYXRPC_MOVIE_PATH];  /* Canonical absolute source location. */
} MovieSource;


/* EN: Release the reader lease on its owner after import.
 * RU: Освободить заимствованный ресурс у владельца после импорта. */
static void release_source(void *state)
{
    MovieSource *source = state;
    free(source->owned);
    free(source);
}


/* EN: Read a canonical path from the in-memory overlay or the existing Styx file route.
 * RU: Прочитать канонический путь из памяти проекта либо по существующему маршруту Styx. */
static FVM_Result read_movie_source(FVM_StyxRpcMovies *movies, const char *path, unsigned char **owned,
                                    FVM_SWFLibrarySource *out)
{
    const FVM_PlaybackImage *asset = fvm_playback_project_asset(movies->project, path);
    FVM_Result result;
    out->location = path;
    if (asset)
    {
        out->bytes = asset->swf;
        out->size = asset->swf_size;
        return FVM_OK;
    }
    result = fvm_styxrpc_read_asset(movies->session, path + 1, movies->limit, owned, &out->size);
    out->bytes = *owned;
    return result;
}


/* EN/RU: See movie_load.h. / См. movie_load.h. */
FVM_Result fvm_styxrpc_movie_source(const char *base, const char *reference, FVM_SWFLibrarySource *out,
                                    void *state)
{
    FVM_StyxRpcMovies *movies = state;
    FVM_Value origin;
    FVM_Result result = fvm_value_string(&origin, base);
    MovieSource *source;
    if (result != FVM_OK)
    {
        return result;
    }
    source = calloc(1, sizeof(*source));
    if (!source)
    {
        return FVM_OUT_OF_MEMORY;
    }
    out->release = release_source;
    out->release_userdata = source;
    if (!resolve(&origin, reference, strlen(reference), source->path))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return read_movie_source(movies, source->path, &source->owned, out);
}


/* EN: Hold the source's open fid and its announced encoded length through completion.
 * RU: Удерживать открытый fid и объявленную длину источника до завершения. */
typedef struct MovieStream
{
    StyxRpcVfsFile *file;                /* Owned opened fid. */
    char path[FVM_STYXRPC_MOVIE_PATH];   /* Canonical absolute path, shared with the VM. */
    size_t size;                        /* Encoded length established by stat on file. */
} MovieStream;


/* EN: Queue cleanup of the held fid and release provider state on the VM owner.
 * RU: Поставить закрытие fid в очередь и освободить состояние у владельца VM. */
static void release_movie_stream(void *state)
{
    MovieStream *stream = state;
    if (stream->file)
    {
        styxrpc_vfs_close(stream->file, 1);
    }
    free(stream);
}


/* EN: Read one native Styx chunk at offset into bytes, which holds capacity
 * bytes. The opened fid in state bounds the request to its effective iounit.
 * On success report the confirmed count in used. Probe EOF after the final
 * chunk to confirm the announced length. May block on the VM owner.
 * RU: Прочитать одну порцию Styx со смещения offset в bytes ёмкостью capacity.
 * Открытый fid в state ограничивает запрос своим действующим iounit. При успехе
 * записать подтверждённое число байтов в used. После последней порции проверить
 * конец файла на объявленной длине. Владелец VM может ждать ответа. */
static FVM_Result read_movie_chunk(void *state, size_t offset, void *bytes, size_t capacity, size_t *used)
{
    MovieStream *stream = state;
    StyxTransfer chunk;
    styxclientread(stream->file, offset, bytes, capacity, &chunk);
    if (!chunk.success)
    {
        return FVM_ERROR;
    }
    if (chunk.count == stream->size - offset)
    {
        unsigned char extra;
        StyxTransfer tail;
        styxclientread(stream->file, stream->size, &extra, sizeof(extra), &tail);
        if (!tail.success || tail.count)
        {
            return FVM_ERROR;
        }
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
    FVM_Result result = fvm_value_string(&origin, base);
    if (result != FVM_OK || !resolve(&origin, reference, strlen(reference), path))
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
    if (styxrpc_vfs_open(movies->session, path + 1, STYXRPC_FILE_READ, &stream->file) != STYXRPC_IO_OK)
    {
        return FVM_NOT_FOUND;
    }
    if (styxrpc_vfs_file_stat(stream->file, &info) != STYXRPC_IO_OK || info.directory ||
        !info.length || info.length > movies->limit)
    {
        return FVM_INVALID_ARGUMENT;
    }
    stream->size = (size_t)info.length;
    out->location = stream->path;
    out->size = stream->size;
    out->read = read_movie_chunk;
    return FVM_OK;
}


/* EN: Stage one bounded SWF and publish only after complete validation.
 * RU: Получить SWF ограниченного размера и опубликовать после полной проверки. */
static FVM_Result replace_movie(FVM_StyxRpcMovies *movies, const FVM_StyxRpcMovieRequest *request)
{
    unsigned char *owned = NULL;
    FVM_SWFLibrarySource source = {0};
    FVM_Result result = read_movie_source(movies, request->path, &owned, &source);
    if (result == FVM_OK)
    {
        result = fvm_movieclip_replace_swf(movies->context, request->target, source.bytes, source.size,
            source.location, strlen(source.location));
    }
    free(owned);
    return result;
}


/* [GC:] EN/RU: See movie_load.h. / См. movie_load.h. */
void fvm_styxrpc_movies_finish(FVM_StyxRpcMovies *movies, int apply)
{
    size_t index;
    if (!movies)
    {
        return;
    }
    for (index = 0; index < movies->pending; ++index)
    {
        FVM_StyxRpcMovieRequest *request = movies->queue + index;
        if (apply)
        {
            int attached = 0;
            FVM_Result status = fvm_movieclip_attached_to(movies->context, request->target, movies->root, &attached);
            if (status == FVM_OK)
            {
                status = attached ? replace_movie(movies, request) : FVM_NOT_FOUND;
            }
            if (status == FVM_OK)
            {
                ++movies->loaded;
                movies->last = FVM_OK;
            }
            else
            {
                fvm_styxrpc_movie_reject(movies, status);
            }
        }
        fvm_gc_unpin(movies->context, request->target);
    }
    movies->pending = 0;
}
