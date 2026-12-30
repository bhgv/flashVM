/* Copyright (c) 2026 bhgv
 * EN: Exact DQP1 playback queue client; retire uncertain effects without replay.
 * RU: Клиент точной очереди DQP1; прекращать неопределённые эффекты без повтора.
 */
#include "flashvm/styxrpc_pcm_queue.h"
#include "styxrpc/pcm_queue.h"
#include "styxrpc/vfs_client.h"
#include <limits.h>
#include <stdlib.h>

struct FVM_StyxPcmQueue
{
    StyxRpcVfsFile *file; /* Owned exact fid. */
    uint64_t position;   /* Confirmed next staging offset. */
    unsigned rate;      /* Samples per second per channel. */
    unsigned channels;  /* Exact channel count. */
    unsigned capacity;  /* Confirmed immutable FIFO frame bound. */
    FVM_StyxPcmStop stop; /* Borrowed cancellation. */
    void *state;       /* Borrowed cancellation state. */
    unsigned char wire[STYXRPC_PCM_QUEUE_BLOCK]; /* S16LE staging scratch. */
};

/* EN: Finish the exact fid's bounded clunk attempt on the I/O worker.
 * A deferred cleanup thread could race a later exclusive device open.
 * RU: Закончить ограниченную попытку clunk точного fid в I/O worker.
 * Отложенное закрытие могло обогнать следующее эксклюзивное открытие. */
static FVM_Result retire(FVM_StyxPcmQueue *q)
{
    if (q->file)
    {
        styxrpc_vfs_close(q->file, 0);
        q->file = NULL;
    }
    return FVM_ERROR;
}

/* EN: Read one complete snapshot; require the confirmed cursor, no staging.
 * RU: Прочитать целый снимок; требовать подтверждённый cursor без накопления. */
static FVM_Result snapshot(FVM_StyxPcmQueue *q, StyxRpcPcmQueueStatus *s)
{
    unsigned char bytes[STYXRPC_PCM_QUEUE_STATUS_SIZE];
    size_t used = 0;
    if (!q->file)
    {
        return FVM_NOT_FOUND;
    }
    if (styxrpc_vfs_file_read_until(q->file, 0, bytes, sizeof(bytes), &used, q->stop, q->state) != STYXRPC_IO_OK ||
        used != sizeof(bytes) || !styxrpc_pcm_queue_decode(bytes, sizeof(bytes), s) ||
        s->rate != q->rate || s->channels != q->channels || s->position != q->position ||
        s->staged_bytes || (q->capacity && s->capacity_frames != q->capacity))
    {
        return retire(q);
    }
    return FVM_OK;
}


/* EN: Open the selected RDWR path; confirm empty paused device.
 * RU: Открыть выбранный RDWR путь; подтвердить пустое устройство на паузе. */
FVM_Result fvm_styxrpc_pcm_queue_open(struct StyxClient *session, const char *path,
    unsigned rate, unsigned channels, FVM_StyxPcmStop stop, void *state, FVM_StyxPcmQueue **out)
{
    FVM_StyxPcmQueue *q;
    StyxRpcPcmQueueStatus s;
    StyxRpcIoOutcome io;
    FVM_Result result;
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = NULL;
    if (!session || !path || !*path || rate < 8000 || rate > 192000 || (channels != 1 && channels != 2))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (sizeof(short) != 2 || SHRT_MIN != -32768 || SHRT_MAX != 32767)
    {
        return FVM_UNSUPPORTED;
    }
    q = calloc(1, sizeof(*q));
    if (!q)
    {
        return FVM_OUT_OF_MEMORY;
    }
    q->rate = rate;
    q->channels = channels;
    q->stop = stop;
    q->state = state;
    if (stop && stop(state))
    {
        free(q);
        return FVM_ERROR;
    }
    /* EN: Bound admission by the ordinary RPC deadline, not deferred cancellation.
     * A racing Topen may acquire the exclusive endpoint; finish its exact clunk
     * before publishing worker retirement. The VM owner never waits on this call.
     * RU: Допуск по обычному таймауту RPC, без отложенной отмены.
     * Topen при гонке может занять устройство; завершить точный clunk до
     * публикации завершения worker. Владелец VM этот вызов не ждёт. */
    io = styxrpc_vfs_open(session, path, STYXRPC_FILE_RDWR, &q->file);
    if (io != STYXRPC_IO_OK)
    {
        free(q);
        return io == STYXRPC_IO_NOT_OPEN ? FVM_NOT_FOUND : FVM_ERROR;
    }
    result = snapshot(q, &s);
    if (result != FVM_OK || !s.flags || s.queued_frames)
    {
        fvm_styxrpc_pcm_queue_close(q);
        return result == FVM_OK ? FVM_UNSUPPORTED : result;
    }
    q->capacity = s.capacity_frames;
    *out = q;
    return FVM_OK;
}


/* EN: Copy a validated snapshot to caller output on success only.
 * RU: Скопировать проверенный снимок в выход только при успехе. */
FVM_Result fvm_styxrpc_pcm_queue_status(FVM_StyxPcmQueue *q, FVM_StyxPcmQueueInfo *out)
{
    StyxRpcPcmQueueStatus s;
    FVM_Result result;
    if (!q || !out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = snapshot(q, &s);
    if (result == FVM_OK)
    {
        out->rate = s.rate;
        out->channels = s.channels;
        out->capacity_frames = s.capacity_frames;
        out->queued_frames = s.queued_frames;
        out->paused = !!(s.flags & STYXRPC_PCM_QUEUE_PAUSED);
    }
    return result;
}

/* EN: Require a whole acknowledged write or retire the fid.
 * RU: Требовать полностью подтверждённую запись либо прекратить fid. */
static FVM_Result write_exact(FVM_StyxPcmQueue *q, uint64_t offset, const void *bytes, size_t size)
{
    size_t used = 0;
    if (!q->file)
    {
        return FVM_NOT_FOUND;
    }
    if (styxrpc_vfs_file_write_until(q->file, offset, bytes, size, &used, q->stop, q->state) != STYXRPC_IO_OK ||
        used != size)
    {
        return retire(q);
    }
    return FVM_OK;
}

/* EN: Send one command; verify the exact current status after it.
 * RU: Отправить одну команду; проверить точное текущее состояние после неё. */
static FVM_Result command(FVM_StyxPcmQueue *q, uint64_t offset, StyxRpcPcmQueueStatus *s)
{
    unsigned char one = 1;
    FVM_Result result = write_exact(q, offset, &one, 1);
    return result == FVM_OK ? snapshot(q, s) : result;
}


/* EN: Submit complete native S16 frames; refuse full FIFO before staging.
 * RU: Отправить целые кадры native S16; отказать при заполнении до staging. */
FVM_Result fvm_styxrpc_pcm_queue_send(FVM_StyxPcmQueue *q, const short *samples, size_t frames)
{
    size_t i, values, bytes;
    StyxRpcPcmQueueStatus s;
    FVM_Result result;
    if (!q || !samples || !frames || frames > sizeof(q->wire) / (2U * q->channels))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = snapshot(q, &s);
    if (result != FVM_OK)
    {
        return result;
    }
    if (frames > s.capacity_frames - s.queued_frames)
    {
        return FVM_NOT_FOUND;
    }
    values = frames * q->channels;
    bytes = values * 2U;
    if (bytes > STYXRPC_PCM_QUEUE_COMMIT - q->position)
    {
        return retire(q);
    }
    for (i = 0; i < values; ++i)
    {
        unsigned value = (unsigned short)samples[i];
        q->wire[2U*i] = (unsigned char)value;
        q->wire[2U*i + 1U] = (unsigned char)(value >> 8);
    }
    result = write_exact(q, q->position, q->wire, bytes);
    if (result != FVM_OK)
    {
        return result;
    }
    q->position += bytes;
    return command(q, STYXRPC_PCM_QUEUE_COMMIT, &s);
}


/* EN: Set and verify actual pause state; retire on uncertainty.
 * RU: Установить и проверить реальную паузу; прекратить при неопределённости. */
FVM_Result fvm_styxrpc_pcm_queue_pause(FVM_StyxPcmQueue *q, int paused)
{
    StyxRpcPcmQueueStatus s;
    FVM_Result result;
    if (!q || (paused != 0 && paused != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = command(q, paused ? STYXRPC_PCM_QUEUE_PAUSE : STYXRPC_PCM_QUEUE_RESUME, &s);
    if (result == FVM_OK && !!s.flags != paused)
    {
        return retire(q);
    }
    return result;
}


/* EN: Discard and verify empty FIFO; retire on uncertainty.
 * RU: Очистить и проверить пустую FIFO; прекратить при неопределённости. */
FVM_Result fvm_styxrpc_pcm_queue_clear(FVM_StyxPcmQueue *q)
{
    StyxRpcPcmQueueStatus s;
    FVM_Result result;
    if (!q)
    {
        return FVM_INVALID_ARGUMENT;
    }
    result = command(q, STYXRPC_PCM_QUEUE_CLEAR, &s);
    if (result == FVM_OK && s.queued_frames)
    {
        return retire(q);
    }
    return result;
}


/* EN: Consume the queue and its exact owned fid; NULL allowed.
 * RU: Освободить очередь и её точный fid; NULL допустим. */
void fvm_styxrpc_pcm_queue_close(FVM_StyxPcmQueue *q)
{
    if (q)
    {
        retire(q);
        free(q);
    }
}
