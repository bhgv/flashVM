/* Copyright (c) 2026 bhgv
 * EN: Precise remote chunk acknowledgements, mode ceilings and uncertain-effect poison.
 * RU: Точные remote chunk acknowledgements, mode ceilings и uncertain-effect poison.
 */
#include "internal.h"


/* EN/RU: One native data operation under connection lock; retain exact Rread/Rwrite count.
 * Одна native data-операция под lock; сохранить точный Rread/Rwrite count. */
static void chunk(StyxFid *fid, unsigned long long offset, void *bytes, size_t size, int writing, StyxCancel *cancel, int watching, StyxTransfer *result)
{
    if (!result)
    {
        return;
    }
    memset(result, 0, sizeof(*result));
    result->confirmed = 1;
    if (!fid || !fid->opened || offset > 0x7fffffffffffffffULL || (!bytes && size) ||
        (writing ? fid->mode == 0 : fid->mode == 1))
    {
        return;
    }
    /* EN: A directory Tread at zero starts a new enumeration on the same fid.
     * RU: Tread каталога с нуля начинает новый обход того же fid. */
    if (fid->poisoned && (writing || offset || fid->mode != 0 || !(fid->qid.type & QTDIR)))
    {
        return;
    }
    if (!size)
    {
        result->success = 1;
        return;
    }
    StyxClient *client = fid->client;
    Fcall request, reply;
    memset(&request, 0, sizeof(request));
    request.type = writing ? Twrite : Tread;
    request.fid = fid->number;
    request.offset = offset;
    request.count = size > fid->unit ? fid->unit : size;
    request.data = bytes;
    pthread_mutex_lock(&client->lock);
    int status = watching ? styxrpcwatch(client, &request, &reply, cancel) : styxrpccancel(client, &request, &reply, cancel);
    result->cancelled = client->cancelled;
    if (status == 1 && reply.count > request.count)
    {
        styxrpcbad(client);
        status = -1;
    }
    if (status == 1)
    {
        fid->poisoned = 0;
        result->count = reply.count;
        result->success = 1;
        if (!writing && reply.count)
        {
            memcpy(bytes, reply.data, reply.count);
        }
    }
    /* EN: A matched Rerror confirms a read failure. A refused write may have effects.
     * RU: Полученный Rerror подтверждает отказ чтения. Запись могла иметь последствия. */
    else if (client->attempted && (writing || status < 0))
    {
        result->uncertain = 1;
        fid->poisoned = 1;
    }
    pthread_mutex_unlock(&client->lock);
}


/* EN: Transfer size bytes at offset on borrowed fid using bytes as input if
 * writing and as output otherwise. Report progress or stop in result. Borrow
 * stop(state) on this thread, using one token for a multiplexed reply wait.
 * RU: Передать до size байтов со смещения offset на заимствованном fid.
 * При writing читать bytes, иначе записывать в bytes. Вернуть исход в result.
 * Вызывать stop(state) в этом потоке, удерживая один токен до ответа мультиплексора. */
static void chunk_until(StyxFid *fid, unsigned long long offset, void *bytes, size_t size,
    int writing, StyxClientStop stop, void *state, StyxTransfer *result)
{
    if (!result)
    {
        return;
    }
    StyxCancel *cancel = NULL;
    if (stop && stop(state))
    {
        *result = (StyxTransfer){.confirmed = 1, .cancelled = 1};
        return;
    }
    if (stop && fid && fid->client->mux)
    {
        cancel = styxcancelcreatepoll(stop, state);
        if (!cancel)
        {
            styxopclear(result);
            return;
        }
    }
    chunk(fid, offset, bytes, size, writing, cancel, 0, result);
    if (stop && !styxcancelled(cancel))
    {
        result->cancelled = 0;
    }
    styxcancelfree(cancel);
}


/* EN/RU: See client.h. / См. client.h. */
void styxclientreaduntil(StyxFid *fid, unsigned long long offset, void *bytes, size_t size,
    StyxClientStop stop, void *state, StyxTransfer *result)
{
    chunk_until(fid, offset, bytes, size, 0, stop, state, result);
}


/* EN/RU: See client.h. / См. client.h. */
void styxclientwriteuntil(StyxFid *fid, unsigned long long offset, const void *bytes, size_t size,
    StyxClientStop stop, void *state, StyxTransfer *result)
{
    chunk_until(fid, offset, (void *)bytes, size, 1, stop, state, result);
}


/* EN/RU: See client.h; no metadata preflight or read replay.
 * См. client.h; без metadata preflight и read replay. */
void styxclientread(StyxFid *fid, unsigned long long offset, void *bytes, size_t size, StyxTransfer *result)
{
    chunk(fid, offset, bytes, size, 0, NULL, 0, result);
}


/* EN/RU: See client.h; Rerror cannot prove that a write had zero effects.
 * См. client.h; Rerror не доказывает отсутствие write effects. */
void styxclientwrite(StyxFid *fid, unsigned long long offset, const void *bytes, size_t size, StyxTransfer *result)
{
    chunk(fid, offset, (void *)bytes, size, 1, NULL, 0, result);
}


/* EN/RU: See client.h; explicit native cancellation is accepted only by fd owner mode.
 * См. client.h; explicit cancellation принимается только fd owner mode. */
void styxclientreadcancel(StyxFid *fid, unsigned long long offset, void *bytes, size_t size, StyxCancel *cancel, StyxTransfer *result)
{
    if (fid && fid->client->mux)
    {
        chunk(fid, offset, bytes, size, 0, cancel, 0, result);
    }
    else if (result)
    {
        memset(result, 0, sizeof(*result));
        result->confirmed = 1;
    }
}


/* EN/RU: See client.h; preserve original write acknowledgement if it wins the flush race.
 * См. client.h; сохранить original write acknowledgement при победе над flush. */
void styxclientwritecancel(StyxFid *fid, unsigned long long offset, const void *bytes, size_t size, StyxCancel *cancel, StyxTransfer *result)
{
    if (fid && fid->client->mux)
    {
        chunk(fid, offset, (void *)bytes, size, 1, cancel, 0, result);
    }
    else if (result)
    {
        memset(result, 0, sizeof(*result));
        result->confirmed = 1;
    }
}


/* EN/RU: See client.h; explicit cancel is mandatory, fd-owner keeps remaining RPC capacity.
 * См. client.h; explicit cancel обязателен, fd-owner сохраняет оставшуюся RPC capacity. */
void styxclientreadwatch(StyxFid *fid, unsigned long long offset, void *bytes, size_t size, StyxCancel *cancel, StyxTransfer *result)
{
    if (fid && cancel && styxclientwatchable(fid->client))
    {
        chunk(fid, offset, bytes, size, 0, cancel, 1, result);
    }
    else if (result)
    {
        memset(result, 0, sizeof(*result));
        result->confirmed = 1;
    }
}
