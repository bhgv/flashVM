/* Copyright (c) 2026 bhgv
 * EN: Native PCM frames over the existing ordinary cancellable Styx client.
 * RU: Нативные PCM-кадры через существующий обычный отменяемый Styx-клиент.
 */
#include "flashvm/styxrpc_pcm.h"
#include "styxrpc/vfs_client.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PCM_WIRE_BYTES (FVM_STYX_PCM_MAX_FRAMES * 4U) /* One stereo transfer. */
#define PCM_CTL_BYTES 128U /* Maximum canonical control text with terminator. */


/* EN: One exact authorized open, owned by a serialized host I/O worker.
 * RU: Одно точное выданное открытие, принадлежит I/O worker хоста. */
struct FVM_StyxPcm
{
    StyxRpcVfsFile *file;       /* Owned fid, NULL after stop/retirement. */
    uint64_t position;         /* Confirmed next byte offset. */
    unsigned direction;        /* Immutable capture/playback. */
    unsigned rate;             /* Exact sample rate in Hz. */
    unsigned channels;         /* Exact channel count. */
    FVM_StyxPcmStop stop;       /* Borrowed optional cancellation function. */
    void *state;                /* Borrowed cancellation state. */
    unsigned char wire[PCM_WIRE_BYTES]; /* Scratch little-endian bytes. */
};


/* EN: Convert SDK result to the existing coarse FlashVM host result contract.
 * RU: Преобразовать статус SDK в существующий общий статус хоста FlashVM. */
static FVM_Result outcome(StyxRpcIoOutcome status)
{
    return status == STYXRPC_IO_OK ? FVM_OK :
        (status == STYXRPC_IO_NOT_OPEN ? FVM_NOT_FOUND : FVM_ERROR);
}


/* EN: Finish the bounded clunk attempt on the same I/O worker. A deferred
 * clunk would race the next exclusive capture/playback open.
 * RU: Завершить ограниченную попытку clunk в том же I/O worker. Отложенный
 * clunk мог бы вступить в гонку со следующим эксклюзивным открытием. */
static void retire(FVM_StyxPcm *stream)
{
    if (stream->file)
    {
        styxrpc_vfs_close(stream->file, 0);
        stream->file = NULL;
    }
}


/* EN: Read bounded metadata from the explicit ctl path and match the exact
 * device format/direction subset. This is format confirmation, not authorization.
 * RU: Прочитать ограниченные метаданные по явному пути ctl и проверить
 * точное подмножество формата/направлений. Это проверка формата, не выдача прав. */
static FVM_Result check_control(struct StyxClient *session, const char *control,
    unsigned direction, unsigned rate, unsigned channels, FVM_StyxPcmStop stop, void *state)
{
    StyxRpcVfsFile *ctl = NULL;
    char text[PCM_CTL_BYTES];
    size_t used = 0;
    unsigned grant;
    StyxRpcIoOutcome status;
    if (stop && stop(state))
    {
        return FVM_ERROR;
    }
    status = styxrpc_vfs_open(session, control, STYXRPC_FILE_READ, &ctl);
    if (status != STYXRPC_IO_OK)
    {
        return outcome(status);
    }
    status = styxrpc_vfs_file_read_until(ctl, 0, text, sizeof(text), &used, stop, state);
    styxrpc_vfs_close(ctl, 0);
    if (status != STYXRPC_IO_OK)
    {
        return outcome(status);
    }
    for (grant = 1; grant <= 3; ++grant)
    {
        if (grant & direction)
        {
            char expected[PCM_CTL_BYTES];
            /* All numbers were bounded before entry (6 + 1 + 1 digits);
             * the fixed text and terminator fit in PCM_CTL_BYTES.
             * Все числа ограничены до вызова; текст и NUL помещаются. */
            int length = sprintf(expected,
                "enc pcm\nrate %u\nbits 16\nchans %u\nendian little\ndirections %u\n",
                rate, channels, grant);
            if (length > 0 && (size_t)length == used && used < sizeof(expected) &&
                !memcmp(expected, text, used))
            {
                return FVM_OK;
            }
        }
    }
    return FVM_UNSUPPORTED;
}


/* EN: Verify exact geometry and open the explicitly identified device fid.
 * RU: Проверить точную геометрию и открыть явно указанный fid устройства. */
FVM_Result fvm_styxrpc_pcm_open(struct StyxClient *session, const char *data,
    const char *control, unsigned direction, unsigned rate, unsigned channels,
    FVM_StyxPcmStop stop, void *state, FVM_StyxPcm **out)
{
    FVM_Result result;
    FVM_StyxPcm *stream;
    StyxRpcIoOutcome status;
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *out = NULL;
    if (!session || !data || !*data || !control || !*control || !strcmp(data, control) ||
        (direction != FVM_STYX_PCM_CAPTURE && direction != FVM_STYX_PCM_PLAYBACK) ||
        rate < 8000 || rate > 192000 || (channels != 1 && channels != 2))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (sizeof(short) != 2 || SHRT_MIN != -32768 || SHRT_MAX != 32767)
    {
        return FVM_UNSUPPORTED;
    }
    result = check_control(session, control, direction, rate, channels, stop, state);
    if (result != FVM_OK)
    {
        return result;
    }
    stream = calloc(1, sizeof(*stream));
    if (!stream)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (stop && stop(state))
    {
        free(stream);
        return FVM_ERROR;
    }
    /* EN: Topen may acquire an exclusive device even when stop races it.
     * Complete ordinary bounded admission, then retire it before returning.
     * RU: Topen может занять устройство при гонке с stop. Завершить обычный
     * ограниченный допуск, затем закрыть fid до возврата. */
    status = styxrpc_vfs_open(session, data,
        direction == FVM_STYX_PCM_CAPTURE ? STYXRPC_FILE_READ : STYXRPC_FILE_WRITE,
        &stream->file);
    if (status != STYXRPC_IO_OK)
    {
        free(stream);
        return outcome(status);
    }
    if (stop && stop(state))
    {
        retire(stream);
        free(stream);
        return FVM_ERROR;
    }
    stream->direction = direction;
    stream->rate = rate;
    stream->channels = channels;
    stream->stop = stop;
    stream->state = state;
    *out = stream;
    return FVM_OK;
}


/* EN: Require an exact full acknowledgement, otherwise retire. Check range
 * before transport; no repeated effects after uncertainty.
 * RU: Требовать точное полное подтверждение, иначе прекратить поток.
 * Проверить диапазон до транспорта; без повторов после неопределённости. */
static FVM_Result transfer(FVM_StyxPcm *stream, size_t bytes)
{
    size_t used = 0;
    StyxRpcIoOutcome status;
    if (!stream->file)
    {
        return FVM_NOT_FOUND;
    }
    if (bytes > STYXRPC_VFS_OFFSET_MAX - stream->position)
    {
        retire(stream);
        return FVM_ERROR;
    }
    status = stream->direction == FVM_STYX_PCM_CAPTURE ?
        styxrpc_vfs_file_read_until(stream->file, stream->position, stream->wire,
            bytes, &used, stream->stop, stream->state) :
        styxrpc_vfs_file_write_until(stream->file, stream->position, stream->wire,
            bytes, &used, stream->stop, stream->state);
    if (status != STYXRPC_IO_OK || used != bytes)
    {
        retire(stream);
        return FVM_ERROR;
    }
    stream->position += used;
    return FVM_OK;
}


/* EN: Capture a bounded PCM block, convert it into native S16 in caller storage.
 * RU: Захватить ограниченный блок PCM, преобразовать в native S16 в буфере вызывающего. */
FVM_Result fvm_styxrpc_pcm_recv(FVM_StyxPcm *stream, size_t frames, short *destination,
    size_t capacity_values, FVM_MediaFrame *out_frame)
{
    size_t values;
    size_t i;
    FVM_Result status;
    if (!out_frame)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memset(out_frame, 0, sizeof(*out_frame));
    if (!stream || stream->direction != FVM_STYX_PCM_CAPTURE || !destination ||
        !frames || frames > FVM_STYX_PCM_MAX_FRAMES ||
        capacity_values < frames * stream->channels)
    {
        return FVM_INVALID_ARGUMENT;
    }
    values = frames * stream->channels;
    status = transfer(stream, values * 2U);
    if (status != FVM_OK)
    {
        return status;
    }
    for (i = 0; i < values; ++i)
    {
        unsigned value = stream->wire[2U*i] | ((unsigned)stream->wire[2U*i+1U] << 8);
        destination[i] = (short)(value >= 32768U ? (long)value - 65536L : (long)value);
    }
    out_frame->kind = FVM_MEDIA_AUDIO;
    out_frame->data = (const unsigned char *)destination;
    out_frame->size = values * 2U;
    out_frame->sample_rate = stream->rate;
    out_frame->channels = stream->channels;
    out_frame->samples = frames;
    return FVM_OK;
}


/* EN: Validate exact native audio geometry and convert into little-endian bytes.
 * RU: Проверить точную геометрию native audio и преобразовать в little-endian. */
FVM_Result fvm_styxrpc_pcm_send(FVM_StyxPcm *stream, const FVM_MediaFrame *frame)
{
    size_t i;
    if (!stream || stream->direction != FVM_STYX_PCM_PLAYBACK || !frame ||
        frame->kind != FVM_MEDIA_AUDIO || !frame->data ||
        !frame->samples || frame->samples > FVM_STYX_PCM_MAX_FRAMES ||
        frame->sample_rate != stream->rate || frame->channels != stream->channels ||
        frame->width || frame->height || frame->stride ||
        frame->size != frame->samples * stream->channels * 2U)
    {
        return FVM_INVALID_ARGUMENT;
    }
    for (i = 0; i < frame->size / 2U; ++i)
    {
        short sample;
        unsigned value;
        memcpy(&sample, frame->data + 2U*i, sizeof(sample));
        value = (unsigned short)sample;
        stream->wire[2U*i] = (unsigned char)value;
        stream->wire[2U*i+1U] = (unsigned char)(value >> 8);
    }
    return transfer(stream, frame->size);
}


/* EN: Existing synchronous media output callback, borrowed stream.
 * RU: Существующий синхронный callback media-output, поток заимствован. */
static FVM_Result output_write(void *state, const FVM_MediaFrame *frame)
{
    return fvm_styxrpc_pcm_send(state, frame);
}


/* EN: Idempotent stop; close the exact fid and discard queued output.
 * RU: Идемпотентная остановка: закрыть точный fid, отбросить очередь. */
static FVM_Result output_stop(void *state)
{
    retire(state);
    return FVM_OK;
}


/* EN: Publish the existing output table only for a live playback fid.
 * RU: Выдать таблицу существующего вывода только для живого fid вывода. */
FVM_Result fvm_styxrpc_pcm_output(FVM_StyxPcm *stream, FVM_MediaOutput *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    memset(out, 0, sizeof(*out));
    if (!stream || stream->direction != FVM_STYX_PCM_PLAYBACK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!stream->file)
    {
        return FVM_NOT_FOUND;
    }
    out->struct_size = sizeof(*out);
    out->userdata = stream;
    out->write = output_write;
    out->stop = output_stop;
    return FVM_OK;
}


/* EN: Retire any still-open fid and free the owned stream.
 * RU: Закрыть оставшийся открытый fid и освободить поток. */
void fvm_styxrpc_pcm_close(FVM_StyxPcm *stream)
{
    if (stream)
    {
        retire(stream);
        free(stream);
    }
}
