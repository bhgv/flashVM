/* Copyright (c) 2026 bhgv
 * EN: Common call adapters for globals and loaded module methods.
 * RU: Общие адаптеры вызовов глобальных функций и методов загруженного модуля.
 */
#ifndef FVM_STYXRPC_MODULE_IMPORT_H
#define FVM_STYXRPC_MODULE_IMPORT_H
#include "flashvm/styxrpc_module.h"
#include "flashvm/styxrpc.h"
#include "flashvm/styxrpc_channel.h"
#include "styxrpc/serve.h"

typedef struct FVM_StyxModuleLease FVM_StyxModuleLease; /* Context-owned request fid reference. */

/* EN: Retain a context-local module lease for another owner. NULL is accepted.
 * RU: Удержать локальную аренду для ещё одного владельца. NULL допустим. */
void fvm_styxrpc_live_lease_retain(FVM_StyxModuleLease *lease);


/* [GC:] EN: Drop one nullable lease reference, deferring its last clunk if requested.
 * RU: Снять ссылку на аренду или принять NULL. При deferred отложить последний clunk. */
void fvm_styxrpc_live_lease_release(FVM_StyxModuleLease *lease, int deferred);


/* [GC:] EN: Retire the checked proxy in argv[0] on its owner context. Return a
 * Boolean through out. Extracted methods share the proxy's closed state.
 * RU: Закрыть проверенный прокси из argv[0] в контексте владельца. Вернуть
 * Boolean через out. Извлечённые методы используют состояние того же прокси. */
FVM_Result fvm_styxrpc_unload_module(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *argv, FVM_Value *out, void *state);


/* EN: Invoke a scalar target from state. / RU: Вызвать скалярную цель из state. */
FVM_Result fvm_styxrpc_invoke_int(FVM_Context *, FVM_Object *, unsigned,
    const FVM_Value *, FVM_Value *, void *);

/* EN: Invoke a managed target from state. / RU: Вызвать управляемую цель из state. */
FVM_Result fvm_styxrpc_invoke_managed(FVM_Context *, FVM_Object *, unsigned,
    const FVM_Value *, FVM_Value *, void *);

/* EN: Invoke a graph target from state. / RU: Вызвать цель графа из state. */
FVM_Result fvm_styxrpc_invoke_graph(FVM_Context *, FVM_Object *, unsigned,
    const FVM_Value *, FVM_Value *, void *);

/* EN: Invoke a channel binding from state, optionally lending arguments.
 * RU: Вызвать привязку каналов из state, при необходимости передать аргументы. */
FVM_Result fvm_styxrpc_invoke_channels(FVM_Context *, FVM_Object *, unsigned,
    const FVM_Value *, FVM_Value *, void *);

/* [GC:] EN: Convert one AS argument to the checked int or big signature and
 * return the exact value on the owner. Borrow directory or resolve binding's path
 * if NULL. Pump reverse callbacks when reverse is present. Raise on call failure.
 * RU: Преобразовать один аргумент AS по сигнатуре int или big и вернуть точное
 * значение у владельца. Заимствовать directory либо искать путь binding при NULL.
 * Обслуживать reverse при наличии. При ошибке вызова выдать исключение. */
FVM_Result fvm_styxrpc_scalar_at(FVM_Context *, struct StyxFid *, const FVM_StyxRpcImport *,
    uint32_t, unsigned, const FVM_Value *, FVM_Value *, StyxRpcServer *);
FVM_Result fvm_styxrpc_managed_at(FVM_Context *, struct StyxFid *, const StyxRpcManagedTarget *,
    unsigned, const FVM_Value *, FVM_Value *, StyxRpcServer *, StyxRpcRefNames);
FVM_Result fvm_styxrpc_graph_at(FVM_Context *, struct StyxFid *, const StyxRpcManagedTarget *,
    unsigned, const FVM_Value *, FVM_Value *, StyxRpcServer *, StyxRpcRefNames);
FVM_Result fvm_styxrpc_channels_at(FVM_Context *, struct StyxFid *, const FVM_StyxRpcChannelArguments *,
    unsigned, const FVM_Value *, FVM_Value *, FVM_StyxModuleLease *, StyxRpcServer *, StyxRpcRefNames);

 /* [GC:] EN: Validate and load on a clone of the held unopened module directory.
 * Consume the optional request fid only on success and clear its caller slot.
 * Borrow reverse for native progress on methods selected by scoped bit positions.
 * RU: Проверить и загрузить на клоне удерживаемого неоткрытого каталога.
 * Принять необязательный fid запроса только при успехе и очистить слот вызывающего.
 * Заимствовать reverse для нативного обслуживания методов, отмеченных в scoped. */
FVM_Result fvm_styxrpc_module_load_at(FVM_Context *, struct StyxFid *, const FVM_StyxRpcLoadSpec *,
    struct StyxFid **lease, FVM_Value *, StyxRpcServer *reverse, uint32_t scoped);

/* EN: Read the description of the loaded proxy argument on its owner context.
 * RU: Прочитать описание прокси из аргумента у владельца контекста. */
FVM_Result fvm_styxrpc_proxy_info(FVM_Context *, FVM_Object *, unsigned,
    const FVM_Value *, FVM_Value *, void *);
#endif
