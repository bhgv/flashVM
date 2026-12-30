/* Copyright (c) 2026 bhgv
 * EN: Ordinary StyxRPC audio/audioctl nodes with per-fid exact PCM streams.
 * RU: Обычные узлы audio/audioctl в StyxRPC, точный PCM-поток на fid.
 */
#include "pcm_tree.h"
#include "pcm_queue_fid.h"
#include "styxrpc/pcm_control.h"
#include "phy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PCM_ROOT 0U /* Publication root Qid. */
#define PCM_DATA 1U /* Nonseekable byte stream. */
#define PCM_CTL 2U  /* Read-only format and direction metadata. */
#define PCM_QUEUE 3U /* Optional per-fid playback FIFO. */


/* EN: The owner publishes immutable metadata for all fids.
 * RU: Владелец публикует неизменяемые метаданные для всех fid. */
struct DvmPcmTree
{
    const DvmPcmDriver *driver; /* Borrowed immutable table. */
    void *state;                /* Borrowed driver configuration. */
    unsigned directions;       /* Granted capture/playback bits. */
    DvmPcmFormat format;        /* Exact stream format. */
    const DvmPcmQueueDriver *queue_driver; /* Optional borrowed driver. */
    StyxRpcEntry entries[3];    /* Stable child nodes. */
    char control[128];          /* Read-only format text. */
    size_t length;              /* Exact text byte count. */
};


/* EN: Each successful open owns a private stream or borrows metadata.
 * RU: Успешное открытие владеет потоком либо заимствует метаданные. */
typedef struct PcmFid
{
    const DvmPcmTree *tree; /* Borrowed publication; immutable. */
    DvmPcmStream *stream;   /* Owned PCM stream, NULL for ctl/queue. */
    DvmPcmQueueFid *queue;  /* Owned optional playback FIFO. */
} PcmFid;


/* EN: Enumerate the available stable children of root, by index.
 * RU: Перечислить доступных устойчивых потомков корня по индексу. */
static const StyxRpcEntry *enumerate(void *context, uint64_t directory, size_t index)
{
    DvmPcmTree *tree = context;
    return directory == PCM_ROOT && index < (tree->queue_driver ? 3U : 2U) ? &tree->entries[index] : NULL;
}


/* EN: Resolve a stable node and report its size, zero on a stream.
 * RU: Найти устойчивый узел и вернуть размер, ноль для потока. */
static int node_stat(void *context, uint64_t id, StyxRpcNode *node)
{
    DvmPcmTree *tree = context;
    memset(node, 0, sizeof(*node));
    if (id == PCM_ROOT)
    {
        node->entry = (StyxRpcEntry){PCM_ROOT, "/", 0555, 1};
    }
    else if (id == PCM_DATA || id == PCM_CTL || (id == PCM_QUEUE && tree->queue_driver))
    {
        node->entry = tree->entries[id - 1U];
        node->length = id == PCM_CTL ? tree->length : 0;
    }
    else
    {
        return 0;
    }
    return 1;
}


/* EN: Open the authorized stream, read-only ctl or exact RDWR queue.
 * RU: Открыть разрешённый поток, ctl для чтения либо точную RDWR очередь. */
static int node_open(void *context, uint64_t id, unsigned access, void **cookie)
{
    DvmPcmTree *tree = context;
    unsigned direction = access == STYXRPC_READ ? DVM_PCM_CAPTURE :
        (access == STYXRPC_WRITE ? DVM_PCM_PLAYBACK : 0);
    if ((id != PCM_DATA && id != PCM_CTL && id != PCM_QUEUE) ||
        (id == PCM_QUEUE && (!tree->queue_driver || access != (STYXRPC_READ | STYXRPC_WRITE))) ||
        (id == PCM_CTL && access != STYXRPC_READ) ||
        (id == PCM_DATA && (!direction || !(tree->directions & direction))))
    {
        return 0;
    }
    PcmFid *fid = calloc(1, sizeof(*fid));
    if (!fid)
    {
        return 0;
    }
    fid->tree = tree;
    if (id == PCM_DATA)
    {
        fid->stream = dvm_pcm_open(tree->driver, tree->state, direction, tree->format);
        if (!fid->stream)
        {
            free(fid);
            return 0;
        }
    }
    else if (id == PCM_QUEUE)
    {
        fid->queue = dvm_pcm_queue_fid_open(tree->queue_driver, tree->state, tree->format);
        if (!fid->queue)
        {
            free(fid);
            return 0;
        }
    }
    *cookie = fid;
    return 1;
}


/* EN: Read cancellation from the exact deferred request; state unused.
 * RU: Получить отмену точного отложенного запроса; state не используется. */
static int cancelled(void *state)
{
    (void)state;
    return styxrpc_server_io_cancelled();
}


/* EN: Read a byte stream or static positional metadata; return exact used.
 * RU: Прочитать байтовый поток либо позиционные метаданные; вернуть used. */
static int node_recv(void *cookie, uint64_t offset, void *bytes, size_t capacity, size_t *used)
{
    PcmFid *fid = cookie;
    if (fid->stream)
    {
        return dvm_pcm_recv(fid->stream, offset, bytes, capacity, used, cancelled, NULL);
    }
    if (fid->queue)
    {
        return dvm_pcm_queue_fid_read(fid->queue, offset, bytes, capacity, used, cancelled, NULL);
    }
    *used = 0;
    /* EN: A separate one-byte positional observation, never part of ctl text.
     * This callback stays on the server owner; no wait for a cancelled reader.
     * RU: Отдельное позиционное наблюдение в один байт, не часть текста ctl.
     * Callback остаётся у владельца; не ждать отменённого читателя. */
    if (offset == STYXRPC_PCM_CTL_RETIRE_OFFSET && capacity == 1)
    {
        *(unsigned char *)bytes = styxrpc_server_io_retiring() ?
            STYXRPC_PCM_CTL_RETIRING : STYXRPC_PCM_CTL_IDLE;
        *used = 1;
        return 1;
    }
    if (offset >= fid->tree->length)
    {
        return 1;
    }
    size_t remaining = fid->tree->length - (size_t)offset;
    *used = capacity < remaining ? capacity : remaining;
    if (*used)
    {
        memcpy(bytes, fid->tree->control + (size_t)offset, *used);
    }
    return 1;
}


/* EN: Send bytes to a stream only, including cancellable backend waits.
 * RU: Записать байты только в поток, с отменой ожидания драйвера. */
static int node_send(void *cookie, uint64_t offset, const void *bytes, size_t count, size_t *used)
{
    PcmFid *fid = cookie;
    if (fid->queue)
    {
        return dvm_pcm_queue_fid_write(fid->queue, offset, bytes, count, used, cancelled, NULL);
    }
    return dvm_pcm_send(fid->stream, offset, bytes, count, used, cancelled, NULL);
}


/* EN: Consume the fid only when its pending callback has retired.
 * RU: Освободить fid после завершения его отложенного callback. */
static void node_close(void *cookie)
{
    PcmFid *fid = cookie;
    dvm_pcm_close(fid->stream);
    dvm_pcm_queue_fid_close(fid->queue);
    free(fid);
}


/* EN: Select cancellable deferred transfers for only the audio file.
 * RU: Выбрать отложенные операции с отменой только для аудиофайла. */
static unsigned defer_audio(void *context, uint64_t id)
{
    DvmPcmTree *tree = context;
    if (id == PCM_QUEUE && tree->queue_driver)
    {
        return STYXRPC_READ | STYXRPC_WRITE;
    }
    return id == PCM_DATA ?
        ((tree->directions & DVM_PCM_CAPTURE ? STYXRPC_READ : 0) |
        (tree->directions & DVM_PCM_PLAYBACK ? STYXRPC_WRITE : 0)) : 0;
}

static const StyxRpcTree callbacks = {{enumerate, node_open, node_recv, node_send, node_close},
    node_stat}; /* Immutable ordinary tree operations. */


/* EN: Validate publication settings, create stable readonly metadata.
 * RU: Проверить параметры публикации, создать устойчивые метаданные. */
DvmPcmTree *dvm_pcm_tree_create(const DvmPcmDriver *driver, void *state,
    unsigned directions, DvmPcmFormat format)
{
    return dvm_pcm_tree_create_queued(driver, state, directions, format, NULL);
}

/* EN: Publish audioqueue only when explicitly granted and fully supported.
 * RU: Публиковать audioqueue лишь при явном разрешении и полной поддержке. */
DvmPcmTree *dvm_pcm_tree_create_queued(const DvmPcmDriver *driver, void *state,
    unsigned directions, DvmPcmFormat format, const DvmPcmQueueDriver *queue)
{
    if ((queue && (!(directions & DVM_PCM_PLAYBACK) || !dvm_pcm_queue_driver_valid(queue))) ||
        !driver || !driver->open || !driver->close || !directions ||
        (directions & ~(DVM_PCM_CAPTURE | DVM_PCM_PLAYBACK)) || !dvm_pcm_valid(format) ||
        ((directions & DVM_PCM_CAPTURE) && !driver->recv) ||
        ((directions & DVM_PCM_PLAYBACK) && !driver->send))
    {
        return NULL;
    }
    DvmPcmTree *tree = calloc(1, sizeof(*tree));
    if (!tree)
    {
        return NULL;
    }
    tree->driver = driver;
    tree->queue_driver = queue;
    tree->state = state;
    tree->directions = directions;
    tree->format = format;
    unsigned mode = (directions & DVM_PCM_CAPTURE ? 0444U : 0U) |
        (directions & DVM_PCM_PLAYBACK ? 0222U : 0U);
    tree->entries[0] = (StyxRpcEntry){PCM_DATA, "audio", mode, 0};
    tree->entries[1] = (StyxRpcEntry){PCM_CTL, "audioctl", 0444, 0};
    tree->entries[2] = (StyxRpcEntry){PCM_QUEUE, "audioqueue", 0666, 0};
    int length = snprintf(tree->control, sizeof(tree->control),
        "enc pcm\nrate %u\nbits 16\nchans %u\nendian little\ndirections %u\n",
        format.rate, format.channels, directions);
    if (length < 0 || (size_t)length >= sizeof(tree->control))
    {
        free(tree);
        return NULL;
    }
    tree->length = (size_t)length;
    return tree;
}


/* EN: Consume a delegated transport through the existing hosted server.
 * RU: Передать выданный транспорт существующему hosted-серверу. */
StyxRpcServer *dvm_pcm_tree_serve(DvmPcmTree *tree, struct RemotePhy *phy)
{
    if (!tree)
    {
        phyfree(phy);
        return NULL;
    }
    StyxRpcServer *server = styxrpc_server_create(phy, &callbacks, tree);
    if (server && !styxrpc_server_enable_deferred_io(server, defer_audio))
    {
        styxrpc_server_destroy(server);
        return NULL;
    }
    return server;
}


/* EN: Release immutable publication after server teardown.
 * RU: Освободить неизменяемую публикацию после закрытия сервера. */
void dvm_pcm_tree_destroy(DvmPcmTree *tree)
{
    free(tree);
}
