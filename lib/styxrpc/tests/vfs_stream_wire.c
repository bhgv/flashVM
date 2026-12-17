/* Copyright (c) 2026 bhgv
 * EN: Check pollable VFS streams against a peer that holds exact Styx replies.
 * RU: Проверить потоки VFS с опросом у провайдера, удерживающего точные ответы Styx.
 */
#include <lib9.h>
#include <styx.h>
#include "client.h"
#include "styxrpc/vfs_client.h"
#include "styxrpc/vfs_stream.h"
#include "serial_transport.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define FRAME_BYTES 256U /* Negotiated full frame size. */
#define FILE_BYTES 9U    /* Announced size of an ordinary file. */
#define READ_UNIT 4U     /* Peer-advertised open data window, below msize. */
#define POLL_STEPS 1000U /* Allow one second for local worker scheduling. */

typedef enum Case
{
    Complete,    /* Short replies and final EOF succeed. */
    Empty,       /* Confirm EOF at offset zero. */
    EmptyGrew,   /* Reject a zero-length stat when the same fid has data. */
    HoldOpen,    /* Stop while awaiting the remote open on the stream fid. */
    HoldStat,    /* Stop at the second, open-fid metadata request. */
    HoldRead,    /* Stop while awaiting the first data reply. */
    HoldEnd,     /* Stop while awaiting EOF after the last data reply. */
    EarlyEnd,    /* Reject EOF before the announced size. */
    TrailingData, /* Reject bytes at the announced EOF. */
    WaitWriteTag, /* Wait for the only tag before a write. */
    CancelWriteTag, /* Cancel before that write is admitted. */
    WaitStatTag /* Wait for the only tag before a VFS control call. */
} Case;

typedef struct Peer
{
    int fd;            /* Owned provider endpoint until serve returns. */
    Case scenario;     /* Selected reply gate or injected length mismatch. */
    u32int source;     /* Stream fid, observed in one exact Twalk. */
    u32int survivor;   /* Independent fid read while a reply is held. */
    unsigned stats;    /* Tstat requests for the stream fid only. */
    unsigned reads;    /* Positive stream data requests. */
    unsigned tail;     /* One-byte EOF probes received by the provider. */
    unsigned controls; /* Confirmed survivor reads on the same connection. */
    unsigned writes;   /* Survivor writes observed on the wire. */
    ushort held_tag;   /* Saved tag of the request that needs a Tflush. */
    int held;          /* Atomic publication of the held reply. */
    int serial;        /* Peer expects one ordinary request at a time. */
    int released;      /* Atomic permission to finish a serial or pressure reply. */
    int clunked;       /* Atomic observation of Tclunk for the stream fid. */
    unsigned flushes;  /* Exact provider-observed Tflush count. */
    int clean;         /* Successful provider shutdown at a frame boundary. */
} Peer;

static int await(const int *flag);


/* EN: Select cases with a one-tag mux and a stalled original read.
 * RU: Выбрать проверки с одним тегом и задержанным исходным чтением. */
static int pressure(const Peer *peer)
{
    return peer->scenario >= WaitWriteTag;
}


/* EN: Get the source size announced by this peer.
 * RU: Получить объявленный размер источника этого провайдера. */
static size_t source_size(const Peer *peer)
{
    return peer->scenario == Empty || peer->scenario == EmptyGrew ? 0 : FILE_BYTES;
}


/* EN: Encode one ordinary readable file's stat in extra. Return wire length.
 * RU: Закодировать метаданные обычного файла в extra. Вернуть длину записи. */
static unsigned encode_stat(uchar *extra, unsigned capacity, size_t size)
{
    Dir stat = {.name = "file", .uid = "test", .gid = "test", .muid = "test",
        .mode = 0444, .length = size, .qid = {.path = 1}};
    return convD2M(&stat, extra, capacity);
}


/* EN: Answer the request on the stream or survivor fid. Store the reply data
 * in extra when necessary; caller keeps these bytes until encoding finishes.
 * RU: Ответить на запрос к fid потока или контрольного файла. При необходимости
 * записать байты ответа в extra. Вызывающий удерживает их до кодирования. */
static int answer(Peer *peer, const Fcall *request, Fcall *reply, uchar *extra)
{
    switch (request->type)
    {
    case Tversion:
        reply->msize = FRAME_BYTES;
        reply->version = VERSION9P;
        return 1;
    case Tattach:
        reply->qid.type = QTDIR;
        return 1;
    case Twalk:
        if (request->nwname != 1)
        {
            return 0;
        }
        reply->nwqid = 1;
        reply->wqid[0].path = 1;
        if (!strcmp(request->wname[0], "source"))
        {
            peer->source = request->newfid;
            return 1;
        }
        if (!strcmp(request->wname[0], "survivor"))
        {
            peer->survivor = request->newfid;
            return 1;
        }
        return 0;
    case Tstat:
        peer->stats += request->fid == peer->source;
        reply->nstat = encode_stat(extra, FRAME_BYTES, request->fid == peer->source ? source_size(peer) : FILE_BYTES);
        reply->stat = extra;
        return reply->nstat > 2;
    case Topen:
        reply->qid.path = 1;
        reply->iounit = READ_UNIT;
        return request->mode == (request->fid == peer->survivor && pressure(peer) ? ORDWR : OREAD);
    case Tread:
        if (request->fid == peer->survivor)
        {
            ++peer->controls;
            reply->count = 1;
            reply->data = "q";
            return request->offset == 0 && request->count == 1;
        }
        if (request->fid != peer->source || request->offset > source_size(peer))
        {
            return 0;
        }
        if (request->offset == source_size(peer))
        {
            ++peer->tail;
            reply->count = peer->scenario == TrailingData || peer->scenario == EmptyGrew;
            reply->data = "!";
            return request->count == 1;
        }
        ++peer->reads;
        reply->count = peer->scenario == EarlyEnd ? 0 : 3;
        reply->data = "123";
        return request->count == (request->offset == 6 ? 3 : READ_UNIT);
    case Twrite:
        ++peer->writes;
        reply->count = 1;
        return request->fid == peer->survivor && !request->offset && request->count == 1 && request->data[0] == 'w';
    case Tclunk:
        if (request->fid == peer->source)
        {
            __atomic_store_n(&peer->clunked, 1, __ATOMIC_RELEASE);
        }
        return 1;
    case Tflush:
        return peer->held && request->oldtag == peer->held_tag && peer->controls == 1 && peer->flushes++ == 0;
    default:
        return 0;
    }
}


/* EN: Withhold one selected original response at the provider, so only a
 * valid Tflush can retire it. The independent survivor's replies still flow.
 * RU: Удержать выбранный исходный ответ у провайдера. Завершить его может
 * только корректный Tflush. Ответы контрольного файла продолжают идти. */
static int gate(Peer *peer, const Fcall *request)
{
    if (!peer->source || request->fid != peer->source)
    {
        return 0;
    }
    return (peer->scenario == HoldOpen && request->type == Topen) ||
        (peer->scenario == HoldStat && request->type == Tstat && peer->stats == 2) ||
        ((peer->scenario == HoldRead || pressure(peer)) && request->type == Tread && !request->offset) ||
        (peer->scenario == HoldEnd && request->type == Tread && request->offset == FILE_BYTES);
}


/* EN: Serve the peer's original-codec 9P frames, checking every full frame.
 * RU: Обслуживать кадры 9P провайдера исходным кодеком с проверкой границ. */
static void *serve(void *opaque)
{
    Peer *peer = opaque;
    uchar frame[FRAME_BYTES], extra[FRAME_BYTES];
    ssize_t received;
    while ((received = recv(peer->fd, frame, 4, MSG_WAITALL)) == 4)
    {
        Fcall request = {0};
        unsigned length = GBIT32(frame);
        if (length < 7 || length > FRAME_BYTES ||
            recv(peer->fd, frame + 4, length - 4, MSG_WAITALL) != (ssize_t)(length - 4) ||
            convM2S(frame, length, &request) != length)
        {
            break;
        }
        Fcall reply = {.type = request.type + 1, .tag = request.tag};
        if (!answer(peer, &request, &reply, extra))
        {
            break;
        }
        const int held = gate(peer, &request);
        const int gate_reply = peer->serial || pressure(peer);
        if (held)
        {
            peer->held_tag = request.tag;
            __atomic_store_n(&peer->held, 1, __ATOMIC_RELEASE);
            if (gate_reply && !await(&peer->released))
            {
                break;
            }
        }
        if (!held || gate_reply)
        {
            length = convS2M(&reply, frame, sizeof(frame));
            if (!length || send(peer->fd, frame, length, MSG_NOSIGNAL) != (ssize_t)length)
            {
                break;
            }
        }
    }
    peer->clean = received == 0;
    close(peer->fd);
    return NULL;
}


/* EN: Wait one millisecond between local polling attempts.
 * RU: Подождать одну миллисекунду между попытками локального опроса. */
static void interval(void)
{
    const struct timespec delay = {0, 1000000};
    nanosleep(&delay, NULL);
}


/* EN: Wait for the worker's wire gate or cleanup observation with a bounded poll.
 * RU: Ограниченным опросом дождаться остановленного сообщения либо очистки. */
static int await(const int *flag)
{
    for (unsigned i = 0; i < POLL_STEPS && !__atomic_load_n(flag, __ATOMIC_ACQUIRE); ++i)
    {
        interval();
    }
    return __atomic_load_n(flag, __ATOMIC_ACQUIRE);
}


/* EN: Poll the open until confirmed, or check a blocked open leaves size intact.
 * RU: Дождаться подтверждения открытия либо проверить сохранность size в ожидании. */
static int open_ready(StyxRpcVfsStream *stream, Peer *peer)
{
    size_t size = 123;
    if (peer->scenario == HoldOpen || peer->scenario == HoldStat)
    {
        return await(&peer->held) && styxrpc_vfs_stream_poll_size(stream, &size) == STYXRPC_STREAM_PENDING && size == 123;
    }
    StyxRpcStreamResult status = STYXRPC_STREAM_PENDING;
    for (unsigned i = 0; i < POLL_STEPS && status == STYXRPC_STREAM_PENDING; ++i)
    {
        status = styxrpc_vfs_stream_poll_size(stream, &size);
        if (status == STYXRPC_STREAM_PENDING && size != 123)
        {
            return 0;
        }
        interval();
    }
    if (peer->scenario == EmptyGrew)
    {
        return status == STYXRPC_STREAM_ERROR && size == 123;
    }
    return status == STYXRPC_STREAM_OK && size == source_size(peer);
}


/* EN: Submit then poll one chunk, using a fresh temporary read buffer each
 * time. On every pending poll ensure output remains untouched.
 * RU: Запустить порцию и опрашивать её со свежим буфером. На каждом ожидании
 * убедиться в сохранности выходов. */
static StyxRpcStreamResult next(StyxRpcVfsStream *stream, size_t offset, size_t capacity)
{
    StyxRpcStreamResult status = STYXRPC_STREAM_PENDING;
    for (unsigned i = 0; i < POLL_STEPS && status == STYXRPC_STREAM_PENDING; ++i)
    {
        char bytes[READ_UNIT] = {0};
        size_t used = 123;
        status = styxrpc_vfs_stream_read(stream, offset, bytes, capacity, &used);
        if (status == STYXRPC_STREAM_OK ?
            (used != (offset == FILE_BYTES ? 0 : 3) || (used && memcmp(bytes, "123", 3))) :
            (used != 123 || bytes[0] != 0))
        {
            return STYXRPC_STREAM_INVALID;
        }
        interval();
    }
    return status;
}


/* EN: Drive consecutive short reads, a held stage or malformed EOF.
 * RU: Проверить последовательные короткие ответы, задержку или неверный EOF. */
static int playback(StyxRpcVfsStream *stream, Peer *peer)
{
    if (!open_ready(stream, peer))
    {
        return 0;
    }
    if (peer->scenario == HoldOpen || peer->scenario == HoldStat || peer->scenario == EmptyGrew)
    {
        return 1;
    }
    if (peer->scenario == Empty)
    {
        size_t used = 123;
        return styxrpc_vfs_stream_read(stream, 0, NULL, 0, &used) == STYXRPC_STREAM_OK && used == 0;
    }
    for (size_t offset = 0; offset < FILE_BYTES; offset += 3)
    {
        if ((peer->scenario == HoldRead && !offset) || (peer->scenario == HoldEnd && offset == 6))
        {
            char bytes[READ_UNIT] = {0};
            size_t used = 123;
            return styxrpc_vfs_stream_read(stream, offset, bytes, READ_UNIT, &used) == STYXRPC_STREAM_PENDING &&
                !bytes[0] && used == 123 && await(&peer->held) &&
                styxrpc_vfs_stream_read(stream, offset, bytes, READ_UNIT, &used) == STYXRPC_STREAM_PENDING &&
                !bytes[0] && used == 123;
        }
        const StyxRpcStreamResult status = next(stream, offset, READ_UNIT);
        if (peer->scenario == EarlyEnd || (peer->scenario == TrailingData && offset == 6))
        {
            return status == STYXRPC_STREAM_ERROR;
        }
        if (status != STYXRPC_STREAM_OK)
        {
            return 0;
        }
    }
    return next(stream, FILE_BYTES, 0) == STYXRPC_STREAM_OK;
}


#include "vfs_stream_pressure.inc"


/* EN: Mount a fresh provider, exercise scenario, and confirm the worker
 * clunks autonomously before shutting down the session. A held request
 * permits the survivor to read before cancellation flushes the original tag.
 * RU: Подключить нового провайдера, проверить scenario и дождаться Tclunk
 * работника до закрытия сессии. При задержке контрольный файл читается до
 * отмены первоначального tag. */
static int exercise(Case scenario, int serial)
{
    int endpoints[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, endpoints))
    {
        return 0;
    }
    pthread_t provider;
    Peer peer = {.fd = endpoints[1], .scenario = scenario, .serial = serial};
    if (pthread_create(&provider, NULL, serve, &peer))
    {
        close(endpoints[0]);
        close(endpoints[1]);
        return 0;
    }
    StyxClient *session = serial ? test_serial_mount(endpoints[0], FRAME_BYTES, "fixture") :
        styxclientmountfd(endpoints[0], FRAME_BYTES, "fixture", "", 4000, pressure(&peer) ? 1 : 4);
    StyxRpcVfsFile *survivor = NULL;
    StyxRpcVfsStream *stream = NULL, *queued = NULL;
    const StyxRpcFileMode mode = pressure(&peer) ? STYXRPC_FILE_RDWR : STYXRPC_FILE_READ;
    int passed = session && styxrpc_vfs_open(session, "survivor", mode, &survivor) == STYXRPC_IO_OK &&
        styxrpc_vfs_stream_open(session, "source", FILE_BYTES, &stream) == STYXRPC_STREAM_OK &&
        (pressure(&peer) ? check_capacity(session, stream, survivor, &peer) : playback(stream, &peer));
    const int held = scenario >= HoldOpen && scenario <= HoldEnd;
    if (passed && held && serial)
    {
        size_t sentinel = 123;
        passed = styxclientalive(session) && styxrpc_vfs_stream_open(session, "survivor", FILE_BYTES, &queued) ==
            STYXRPC_STREAM_OK && styxrpc_vfs_stream_poll_size(queued, &sentinel) == STYXRPC_STREAM_PENDING &&
            sentinel == 123 && !__atomic_load_n(&peer.clunked, __ATOMIC_ACQUIRE);
        styxrpc_vfs_stream_close(queued);
        styxrpc_vfs_stream_close(stream);
        stream = NULL;
        passed = passed && !__atomic_load_n(&peer.clunked, __ATOMIC_ACQUIRE);
    }
    if (serial)
    {
        __atomic_store_n(&peer.released, 1, __ATOMIC_RELEASE);
    }
    if (passed && held && !serial)
    {
        char byte = 0;
        size_t used = 0;
        passed = styxrpc_vfs_file_read(survivor, 0, &byte, 1, &used) == STYXRPC_IO_OK && used == 1 && byte == 'q';
    }
    styxrpc_vfs_stream_close(stream);
    passed = passed && await(&peer.clunked);
    styxrpc_vfs_close(survivor, 0);
    styxclientshutdown(session);
    styxclientfree(session);
    pthread_join(provider, NULL);
    passed = passed && peer.clean && peer.flushes == (unsigned)(held && !serial) &&
        peer.writes == (unsigned)(scenario == WaitWriteTag || scenario == CancelWriteTag) &&
        peer.tail == (unsigned)(scenario == Complete || scenario == Empty || scenario == EmptyGrew ||
            scenario == TrailingData || scenario == HoldEnd);
    if (!passed)
    {
        fprintf(stderr, "VFS stream %d failed: metadata=%u data=%u eof=%u controls=%u flushes=%u clunk=%d clean=%d\n",
            scenario, peer.stats, peer.reads, peer.tail, peer.controls, peer.flushes, peer.clunked, peer.clean);
    }
    return passed;
}


/* EN: Run success, held-stage cancellation and length-error cases.
 * RU: Проверить успех, отмену задержанных операций и ошибки длины. */
int main(void)
{
    for (Case scenario = Complete; scenario <= WaitStatTag; ++scenario)
    {
        if (!exercise(scenario, 0) || (scenario <= TrailingData && !exercise(scenario, 1)))
        {
            return 1;
        }
    }
    return 0;
}
