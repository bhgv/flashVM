/* Copyright (c) 2026 bhgv
 * EN: Ordinary mounted file access in detached playback tasks.
 * RU: Доступ отделённых задач плеера к обычным смонтированным файлам.
 */
#ifndef FVM_STYXRPC_WORKER_VFS_H
#define FVM_STYXRPC_WORKER_VFS_H
#include "flashvm/value.h"
#include "../standard/async_worker.h"
#include "styxrpc/channel_arguments.h"


/* EN: Hold a PID and its private argument bus for one active task.
 * RU: Удерживать PID и его шину аргументов за одной активной задачей. */
typedef struct FVM_StyxRpcWorkerScope
{
    StyxRpcArgumentBus *bus; /* Owned by the player until all fids and tasks retire. */
    uint32_t pid;           /* Immutable reverse PID matching bus. */
    int in_use;             /* Protected by the platform registry mutex. */
} FVM_StyxRpcWorkerScope;


/* EN: Keep caller identities disjoint for the lifetime of a paired player.
 * RU: Разделить контексты вызывающих на время работы парного плеера. */
typedef struct FVM_StyxRpcWorkerScopes
{
    FVM_StyxRpcWorkerScope entries[FVM_ASYNC_MAX_TASKS]; /* One slot per admitted task. */
} FVM_StyxRpcWorkerScopes;


/* [GC:] EN: Install exclusive fs root, vfs and os alias in worker. state is the borrowed
 * playback record. Borrow immutable clients and reserve one synchronized caller scope.
 * RU: Установить исключительный корень fs, vfs и зеркало os в worker. state — заимствованная запись
 * плеера. Заимствовать постоянные клиенты и занять один синхронизированный контекст вызова. */
FVM_Result fvm_styxrpc_worker_vfs(FVM_Context *worker, void *state);

#ifdef __cplusplus
extern "C" {
#endif

/* EN: Open a named channel through an authenticated worker VFS binding.
 * RU: Открыть именованный канал через проверенную привязку VFS рабочего потока. */
FVM_Result fvm_styxrpc_worker_channel_open(FVM_Context *, unsigned argc, const FVM_Value *, FVM_Value *);

#ifdef __cplusplus
}
#endif

extern const struct FVM_WorkerRecordCodec fvm_styxrpc_worker_record_codec; /* Paired session codec. */

#endif
