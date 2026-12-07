/* Copyright (c) 2026 bhgv
 * EN: Call one checked module export with a dense list of ActionScript arguments.
 * RU: Вызов одного проверенного экспорта с плотным списком аргументов ActionScript.
 */
#include "session_methods.h"
#include "module_import.h"
#include "managed_values.h"
#include "os_handles.h"
#include "wire_wait.h"
#include "styxrpc/vfs_client.h"
#include <string.h>

#define CALL_ARGUMENT_LIMIT (STYXRPC_MANAGED_SHAPE - 3U) /* Schema bytes excluding parentheses and NUL. */


/* [ASINC] [GC:] EN: Capture one module and bind only name from its published interface.
 * Transfer a rooted proxy to out on success. A live file lease follows the proxy
 * and any result channels. The binding, path and name are borrowed for this call.
 * RU: Захватить модуль и привязать только name из его опубликованного интерфейса.
 * При успехе выдать удержанный прокси в out. Аренда файла следует за прокси и
 * каналами результата. Привязка, путь и имя заимствованы на время вызова. */
static FVM_Result bind_export(FVM_Context *context, FVM_StyxRpcSession *binding,
    const char *path, const char *name, FVM_Value *out)
{
    FVM_StyxRpcMovies *movies = binding->movies;
    struct StyxFid *directory = NULL, *lease = NULL;
    FVM_Worker *worker = NULL;
    StyxRpcModuleStop stop;
    StyxRpcModuleExports exports;
    FVM_StyxRpcLoadSpec spec = {0};
    StyxRpcIoOutcome opened;
    StyxRpcStatus checked;
    uint32_t scoped;
    FVM_Result status = FVM_NOT_FOUND;
    size_t i;
    fvm_worker_current(context, &worker);
    stop = worker ? fvm_styxrpc_worker_stopped : NULL;
    opened = styxrpc_module_capture_until(binding->client, path, NULL, &directory, stop, worker);
    if (opened == STYXRPC_IO_NOT_OPEN && fvm_os_extension(path, ".dis"))
    {
        opened = styxrpc_module_live_open_until(binding->client, path, &directory, &lease, stop, worker);
    }
    if (opened == STYXRPC_IO_CANCELLED)
    {
        return fvm_styxrpc_managed_fail(context, "Styx RPC call cancelled before submission");
    }
    if (opened != STYXRPC_IO_OK)
    {
        return fvm_styxrpc_managed_fail(context, "Styx RPC module is unavailable");
    }
    spec.session = binding->client;
    spec.path = path;
    spec.pid = movies && movies->caller_pid ? movies->caller_pid : binding->program.pid;
    spec.bus = movies ? movies->argument_bus : NULL;
    spec.wait_ms = lease ? FVM_LIVE_MODULE_WAIT_MS : FVM_SESSION_CALL_WAIT_MS;
    checked = styxrpc_module_exports_scoped_at_until(directory, spec.pid, &exports, &scoped, stop, worker);
    if (checked == STYXRPC_OK)
    {
        for (i = 0; i < exports.count; ++i)
        {
            if (!strcmp(exports.methods[i].name, name))
            {
                spec.methods = exports.methods + i;
                spec.count = 1;
                status = fvm_styxrpc_module_load_at(context, directory, &spec, &lease, out,
                    movies ? movies->reverse : NULL, (scoped >> i) & 1U);
                break;
            }
        }
    }
    else if (checked == STYXRPC_CANCELLED)
    {
        status = fvm_styxrpc_managed_fail(context, "Styx RPC call cancelled before submission");
    }
    styxrpc_vfs_close(directory, worker && stop(worker));
    styxrpc_vfs_close(lease, worker && stop(worker));
    if (status == FVM_NOT_FOUND)
    {
        status = fvm_styxrpc_managed_fail(context, "Styx RPC export is unavailable or its contract changed");
    }
    return status;
}


/* [ASINC] [GC:] EN: Resolve args[0] from cwd, find args[1] and snapshot args[2]
 * in positional order. Invoke once through the existing typed module adapter;
 * release the temporary proxy even on failure. out receives the checked result.
 * RU: Разрешить args[0] через cwd, найти args[1] и скопировать args[2] по позициям.
 * Вызвать один раз через общий типизированный адаптер. При ошибке также
 * освободить временный прокси. out получает проверенный результат. */
static FVM_Result call_export(FVM_Context *context, FVM_Object *self, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_StyxRpcSession *binding = state;
    char path[FVM_STYXRPC_ABSOLUTE_PATH];
    char name[STYXRPC_TREE_NAME + 1];
    FVM_Value values[CALL_ARGUMENT_LIMIT], proxy, closed;
    FVM_GCRootScope *roots;
    FVM_Result status;
    uint64_t count = 0;
    (void)self;
    if (argc < 2 || argc > 3 || !binding->client || !fvm_styxrpc_resolve_path(binding, args, path) ||
        !path[1] || !fvm_styxrpc_name(args + 1, name, sizeof(name)) || name[0] == '.' || strchr(name, '/'))
    {
        return FVM_INVALID_ARGUMENT;
    }
    status = fvm_gc_roots_begin(context, &roots);
    if (status != FVM_OK)
    {
        return status;
    }
    fvm_value_undefined(&proxy);
    status = fvm_gc_roots_add(roots, &proxy);
    if (status == FVM_OK && argc == 3 && args[2].type != FVM_VALUE_UNDEFINED)
    {
        status = fvm_styxrpc_fields(context, roots, args + 2, values, CALL_ARGUMENT_LIMIT, &count);
    }
    if (status == FVM_OK)
    {
        status = bind_export(context, binding, path + 1, name, &proxy);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_call(context, proxy.object, name, (unsigned)count, values, out);
        fvm_styxrpc_unload_module(context, NULL, 1, &proxy, &closed, NULL);
    }
    fvm_gc_roots_end(roots);
    return status;
}


/* EN/RU: See session_methods.h. / См. session_methods.h. */
FVM_Result fvm_styxrpc_call_members(FVM_Context *context, FVM_Object *object, FVM_StyxRpcSession *binding)
{
    return fvm_object_define_method_rooted(context, object, "call", call_export, binding, NULL);
}
