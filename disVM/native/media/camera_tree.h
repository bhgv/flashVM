/* Copyright (c) 2026 bhgv
 * EN: Publish an explicitly delegated fixed-format camera through an ordinary VFS tree.
 * RU: Публикация явно выданной камеры фиксированного формата обычным VFS-деревом.
 */
#ifndef DVM_MEDIA_CAMERA_TREE_H
#define DVM_MEDIA_CAMERA_TREE_H
#include "styxrpc/serve.h"
#include "styxrpc/camera_control.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DvmCameraTree DvmCameraTree; /* Owned immutable publication. */
typedef int (*DvmCameraCancel)(void *state); /* Nonzero requests cancellation. */


/* EN: Provider callbacks: open exactly the requested pixel geometry, then fill
 * one complete tight RGBA8 frame per successful recv. Borrow state until close;
 * check cancel during any blocking capture. Never return partial frame success.
 * RU: Драйвер: открыть ровно указанные размеры и выдавать целый плотный RGBA8
 * кадр при успехе recv. Заимствовать state до close; проверять cancel при
 * ожидании захвата. Не сообщать об успехе неполного кадра. */
typedef struct DvmCameraDriver
{
    int (*open)(void *state, unsigned width, unsigned height, void **handle); /* Own handle on success. */
    int (*recv)(void *handle, unsigned char *rgba, size_t size, DvmCameraCancel cancel,
        void *state); /* Fill exact size bytes or fail; called on deferred worker. */
    void (*close)(void *handle); /* Release once after deferred I/O retires. */
} DvmCameraDriver;


/* EN: Validate driver and dimensions, borrow driver/state until destroy, no device open.
 * Return owned tree or NULL on invalid arguments/allocation failure.
 * RU: Проверить драйвер и размеры, заимствовать driver/state до destroy, без открытия.
 * Вернуть дерево во владение либо NULL при ошибке аргументов/памяти. */
DvmCameraTree *dvm_camera_tree_create(const DvmCameraDriver *driver, void *state,
    unsigned width, unsigned height);


/* EN: Consume the delegated transport on every outcome; server borrows tree.
 * Return owned server or NULL. Frame reads are cancellable deferred requests.
 * RU: Принять выданный транспорт при любом исходе; сервер заимствует tree.
 * Вернуть сервер во владение либо NULL. Чтение кадров отложено и отменяемо. */
StyxRpcServer *dvm_camera_tree_serve(DvmCameraTree *tree, struct RemotePhy *phy);


/* EN: Release tree after destroying every borrowing server. NULL accepted.
 * RU: Освободить дерево после уничтожения всех заимствующих серверов. NULL допустим. */
void dvm_camera_tree_destroy(DvmCameraTree *tree);

#ifdef __cplusplus
}
#endif
#endif
