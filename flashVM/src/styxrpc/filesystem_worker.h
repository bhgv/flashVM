/* Copyright (c) 2026 bhgv
 * EN: Bind ordinary files in a paired worker to its session and cooperative stop.
 * RU: Привязка обычных файлов парного потока к его сессии и кооперативной остановке.
 */
#ifndef FVM_STYXRPC_FILESYSTEM_WORKER_H
#define FVM_STYXRPC_FILESYSTEM_WORKER_H
#include "flashvm/worker.h"

struct StyxClient;

typedef struct FVM_StyxRpcWorkerFilesystem FVM_StyxRpcWorkerFilesystem;


/* EN: Install an exclusive root on session and return an owned worker binding.
 * The context must belong to a live worker. Retained file channels share the binding.
 * On failure no binding is published and no mount remains.
 * RU: Установить исключительный корень session и выдать собственную привязку потока.
 * Контекст принадлежит живому потоку. Удержанные файловые каналы разделяют привязку.
 * При ошибке привязка не выдаётся, монтирование не остаётся. */
FVM_Result fvm_styxrpc_filesystem_mount_worker(FVM_Context *context, struct StyxClient *session,
    FVM_StyxRpcWorkerFilesystem **out);


/* EN: Retire the worker binding at context teardown; consumes the owner's reference.
 * Retained channels remain closable but their old worker cannot be dereferenced.
 * NULL is accepted. No wire I/O here.
 * RU: Отозвать привязку при уничтожении контекста, освободив ссылку владельца.
 * Удержанные каналы можно закрыть, но нельзя обращаться к старому потоку.
 * NULL допустим. Без сетевых операций. */
void fvm_styxrpc_filesystem_retire_worker(FVM_StyxRpcWorkerFilesystem *binding);

#endif
