/* Copyright (c) 2026 bhgv
 * EN: Fixed-geometry sequential camera frames and read-only metadata in Styx VFS.
 * RU: Последовательные кадры фиксированного размера и метаданные Styx VFS.
 */
#include "camera_tree.h"
#include "phy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAMERA_ROOT 0U /* Directory Qid. */
#define CAMERA_DATA 1U /* Streaming camera Qid. */
#define CAMERA_CTL 2U /* Immutable control Qid. */


/* EN: Publication is immutable after creation and borrowed by all opened fids.
 * RU: Публикация неизменна после создания и заимствуется открытыми fid. */
struct DvmCameraTree
{
    const DvmCameraDriver *driver; /* Borrowed callback table. */
    void *state; /* Borrowed driver configuration. */
    unsigned width; /* Exact pixels per row. */
    unsigned height; /* Exact rows per frame. */
    size_t bytes; /* Packed frame length. */
    size_t length; /* Canonical metadata length, excludes NUL. */
    char control[STYXRPC_CAMERA_CTL_BYTES]; /* Static control text. */
    StyxRpcEntry entries[2]; /* Stable camera and cameractl nodes. */
};


/* EN: Data fids own one frame and one driver handle; ctl fids borrow only tree.
 * RU: Fid данных владеет кадром и handle, fid ctl заимствует только tree. */
typedef struct CameraFid
{
    const DvmCameraTree *tree; /* Borrowed immutable tree. */
    void *handle; /* Driver-owned capture, released on close. */
    unsigned char *pixels; /* Owned frame, NULL for metadata. */
    uint64_t position; /* Exact next byte offset. */
    size_t cursor; /* Next byte in the retained frame; bytes means empty. */
    int failed; /* Terminal error after uncertain capture. */
} CameraFid;


/* EN: Enumerate the two stable children of root, indexed from zero.
 * RU: Перечислить двух постоянных потомков корня, индексы с нуля. */
static const StyxRpcEntry *enumerate(void *context, uint64_t directory, size_t index)
{
    DvmCameraTree *tree = context;
    return directory == CAMERA_ROOT && index < 2 ? &tree->entries[index] : NULL;
}


/* EN: Return stable modes and ctl length; live data has no finite stat length.
 * RU: Вернуть постоянные режимы и размер ctl; поток не имеет конечного размера. */
static int node_stat(void *context, uint64_t id, StyxRpcNode *node)
{
    DvmCameraTree *tree = context;
    memset(node, 0, sizeof(*node));
    if (id == CAMERA_ROOT)
    {
        node->entry = (StyxRpcEntry){CAMERA_ROOT, "/", 0555, 1};
    }
    else if (id == CAMERA_DATA || id == CAMERA_CTL)
    {
        node->entry = tree->entries[id - 1U];
        node->length = id == CAMERA_CTL ? tree->length : 0;
    }
    else
    {
        return 0;
    }
    return 1;
}


/* EN: Admit read-only opens; allocate a full bounded frame before driver open.
 * RU: Допуск только чтения; выделить ограниченный кадр до открытия драйвера. */
static int node_open(void *context, uint64_t id, unsigned access, void **cookie)
{
    DvmCameraTree *tree = context;
    if (access != STYXRPC_READ || (id != CAMERA_DATA && id != CAMERA_CTL))
    {
        return 0;
    }
    CameraFid *fid = calloc(1, sizeof(*fid));
    if (!fid)
    {
        return 0;
    }
    fid->tree = tree;
    if (id == CAMERA_DATA)
    {
        fid->pixels = malloc(tree->bytes);
        if (!fid->pixels || !tree->driver->open(tree->state, tree->width, tree->height, &fid->handle))
        {
            free(fid->pixels);
            free(fid);
            return 0;
        }
        fid->cursor = tree->bytes;
    }
    *cookie = fid;
    return 1;
}


/* EN: Read cancellation of the calling deferred byte request.
 * RU: Прочитать отмену текущего отложенного запроса байтов. */
static int cancelled(void *state)
{
    (void)state;
    return styxrpc_server_io_cancelled();
}


/* EN: Return one prefix of a retained frame, never cross into the next frame.
 * Exact offsets prevent replay; cancellation after capture retires the fid.
 * RU: Выдать префикс удерживаемого кадра без перехода к следующему.
 * Точные смещения исключают повтор; отмена после захвата завершает fid. */
static int frame_recv(CameraFid *fid, uint64_t offset, void *bytes, size_t capacity, size_t *used)
{
    if (fid->failed || offset != fid->position || capacity > UINT64_MAX - offset || cancelled(NULL))
    {
        return 0;
    }
    if (!capacity)
    {
        return 1;
    }
    if (fid->cursor == fid->tree->bytes)
    {
        if (!fid->tree->driver->recv(fid->handle, fid->pixels, fid->tree->bytes, cancelled, NULL) ||
            cancelled(NULL))
        {
            fid->failed = 1;
            return 0;
        }
        fid->cursor = 0;
    }
    size_t remain = fid->tree->bytes - fid->cursor;
    size_t take = capacity < remain ? capacity : remain;
    memcpy(bytes, fid->pixels + fid->cursor, take);
    if (cancelled(NULL))
    {
        fid->failed = 1;
        return 0;
    }
    fid->cursor += take;
    fid->position += take;
    *used = take;
    return 1;
}


/* EN: Dispatch ordinary data or positional read-only control; zero used on failure.
 * RU: Обслужить обычные данные либо позиционный ctl; при ошибке used равен нулю. */
static int node_recv(void *cookie, uint64_t offset, void *bytes, size_t capacity, size_t *used)
{
    CameraFid *fid = cookie;
    *used = 0;
    if (fid->pixels)
    {
        return frame_recv(fid, offset, bytes, capacity, used);
    }
    if (offset == STYXRPC_CAMERA_CTL_RETIRE_OFFSET && capacity == 1)
    {
        *(unsigned char *)bytes = styxrpc_server_io_retiring() ?
            STYXRPC_CAMERA_CTL_RETIRING : STYXRPC_CAMERA_CTL_IDLE;
        *used = 1;
    }
    else if (offset < fid->tree->length)
    {
        size_t remain = fid->tree->length - (size_t)offset;
        *used = capacity < remain ? capacity : remain;
        if (*used)
        {
            memcpy(bytes, fid->tree->control + (size_t)offset, *used);
        }
    }
    return 1;
}


/* EN: Consume one opened fid only after pending deferred requests finish.
 * RU: Освободить открытый fid только после завершения отложенных запросов. */
static void node_close(void *cookie)
{
    CameraFid *fid = cookie;
    if (fid->pixels)
    {
        fid->tree->driver->close(fid->handle);
        free(fid->pixels);
    }
    free(fid);
}


/* EN: Only live data is deferred; ctl stays on the server owner.
 * RU: Отложены только данные; ctl обслуживается владельцем сервера. */
static unsigned defer_camera(void *context, uint64_t id)
{
    (void)context;
    return id == CAMERA_DATA ? STYXRPC_READ : 0;
}

static const StyxRpcTree callbacks = {{enumerate, node_open, node_recv, NULL, node_close},
    node_stat}; /* Immutable read-only callbacks. */


/* EN/RU: Contract in camera_tree.h. / Контракт в camera_tree.h. */
DvmCameraTree *dvm_camera_tree_create(const DvmCameraDriver *driver, void *state,
    unsigned width, unsigned height)
{
    if (!driver || !driver->open || !driver->recv || !driver->close || !width || !height ||
        width > STYXRPC_CAMERA_MAX_EXTENT || height > STYXRPC_CAMERA_MAX_EXTENT)
    {
        return NULL;
    }
    DvmCameraTree *tree = calloc(1, sizeof(*tree));
    if (!tree)
    {
        return NULL;
    }
    tree->driver = driver;
    tree->state = state;
    tree->width = width;
    tree->height = height;
    tree->bytes = (size_t)width * height * STYXRPC_CAMERA_PIXEL_BYTES;
    int length = snprintf(tree->control, sizeof(tree->control), STYXRPC_CAMERA_CTL_FORMAT, width, height);
    if (length <= 0 || (size_t)length >= sizeof(tree->control))
    {
        free(tree);
        return NULL;
    }
    tree->length = (size_t)length;
    tree->entries[0] = (StyxRpcEntry){CAMERA_DATA, "camera", 0444, 0};
    tree->entries[1] = (StyxRpcEntry){CAMERA_CTL, "cameractl", 0444, 0};
    return tree;
}


/* EN/RU: Contract in camera_tree.h. / Контракт в camera_tree.h. */
StyxRpcServer *dvm_camera_tree_serve(DvmCameraTree *tree, struct RemotePhy *phy)
{
    if (!tree)
    {
        phyfree(phy);
        return NULL;
    }
    StyxRpcServer *server = styxrpc_server_create(phy, &callbacks, tree);
    if (server && !styxrpc_server_enable_deferred_io(server, defer_camera))
    {
        styxrpc_server_destroy(server);
        return NULL;
    }
    return server;
}


/* EN/RU: Contract in camera_tree.h. / Контракт в camera_tree.h. */
void dvm_camera_tree_destroy(DvmCameraTree *tree)
{
    free(tree);
}
