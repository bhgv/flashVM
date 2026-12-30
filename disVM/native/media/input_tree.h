/* Copyright (c) 2026 bhgv
 * EN: Publish ordered authorized input through ordinary VFS files.
 * RU: Публикация упорядоченного разрешённого ввода через обычные файлы VFS.
 */
#ifndef DVM_MEDIA_INPUT_TREE_H
#define DVM_MEDIA_INPUT_TREE_H
#include "styxrpc/serve.h"
#include "styxrpc/input_stream.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DvmInputTree DvmInputTree; /* Owned immutable publication. */
typedef int (*DvmInputCancel)(void *state); /* Nonzero asks the reader to retire. */


/* EN: Native source contract. Opening starts a fresh event stream, without
 * stale events from closed sessions. recv waits for one event or terminal
 * failure; it must observe cancellation during waits. Close runs only after
 * the deferred callback retires. All state is borrowed until destroy.
 * RU: Контракт источника. Открытие начинает свежий поток без старых событий.
 * recv ждёт одно событие либо терминальную ошибку, учитывая отмену.
 * Close выполняется после завершения отложенного вызова. Состояние заимствовано. */
typedef struct DvmInputDriver
{
    int (*open)(void *state, void **handle); /* Own handle on success, otherwise no handle. */
    int (*recv)(void *handle, StyxRpcInputEvent *event, DvmInputCancel cancel, void *state); /* Fill one event. */
    void (*close)(void *handle); /* Release the capture handle exactly once. */
} DvmInputDriver;


/* EN: Validate callback table and contact declaration, borrow driver/state
 * until destroy. Return owned tree or NULL, without opening device.
 * RU: Проверить таблицу callbacks и число контактов, заимствовать driver/state.
 * Вернуть дерево либо NULL, не открывая устройство. */
DvmInputTree *dvm_input_tree_create(const DvmInputDriver *driver, void *state, unsigned contacts);


/* EN: Consume the connected transport in all outcomes. Return a server
 * borrowing the tree; only one server may use a tree. Data reads use the
 * existing cancellable deferred worker.
 * RU: Принять соединённый транспорт при всех исходах. Вернуть сервер,
 * заимствующий дерево; одно дерево обслуживает один сервер. Чтение
 * данных отменяемое и отложенное. */
StyxRpcServer *dvm_input_tree_serve(DvmInputTree *tree, struct RemotePhy *phy);


/* EN: Free the tree after the borrowing server is destroyed. NULL accepted.
 * RU: Освободить дерево после уничтожения сервера. NULL допустим. */
void dvm_input_tree_destroy(DvmInputTree *tree);

#ifdef __cplusplus
}
#endif
#endif
