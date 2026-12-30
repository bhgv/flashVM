/* Copyright (c) 2026 bhgv
 * EN: Give each worker owned VFS bindings over the existing native attachment.
 * RU: Выдать каждому потоку собственные привязки VFS поверх текущего подключения.
 */
#include "worker_vfs.h"
#include "filesystem_worker.h"
#include "flashvm/filesystem.h"
#include "playback_internal.h"
#include "flashvm/movie_preview.h"
#include "session_methods.h"
#include "channel_carrier.h"
#include "../capi/userdata_internal.h"
#include "flashvm/extensions.h"
#include "flashvm/execution.h"
#include "flashvm/userdata.h"
#include "flashvm/gc.h"
#include "../../ports/channel_sync.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#include "worker_bytes.inc"

/* EN: Keep the worker's private path and file adapter alive with its namespace.
 * RU: Удерживать путь и файловый адаптер потока вместе с его пространством имён. */
typedef struct WorkerVfs
{
    FVM_StyxRpcSession binding; /* Worker-owned path state; no launch fids. */
    FVM_StyxRpcWorkerFilesystem *filesystem; /* Owned exclusive root binding. */
    FVM_StyxRpcWorkerScope *scope; /* Borrowed exclusively until the context exits. */
    FVM_DebugTask *debug_task;     /* Owned registration released with the worker's native binding. */
    FVM_StyxRpcMovies files;    /* File and named-channel adapter without a display root. */
} WorkerVfs;


/* EN: Reserve a reverse scope for one worker. Holds the mutex only for local flags.
 * RU: Занять встречный контекст для одного потока. Мьютекс только для локальных флагов. */
static FVM_StyxRpcWorkerScope *reserve_scope(FVM_StyxRpcWorkerScopes *scopes)
{
    FVM_StyxRpcWorkerScope *scope = NULL;
    size_t i;
    fvm_port_registry_lock();
    for (i = 0; i < FVM_ASYNC_MAX_TASKS; ++i)
    {
        if (!scopes->entries[i].in_use)
        {
            scope = &scopes->entries[i];
            scope->in_use = 1;
            break;
        }
    }
    fvm_port_registry_unlock();
    return scope;
}


/* [GC:] EN: Return the worker's scope when no calls can still execute in its context.
 * RU: Вернуть встречный контекст задачи, когда вызовы в её VM уже невозможны. */
static void release(void *state)
{
    WorkerVfs *vfs = state;
    fvm_styxrpc_filesystem_retire_worker(vfs->filesystem);
    fvm_debug_task_detach(vfs->debug_task);
    if (vfs->scope)
    {
        fvm_port_registry_lock();
        vfs->scope->in_use = 0;
        fvm_port_registry_unlock();
    }
    free(vfs);
}


/* [GC:] EN/RU: See worker_vfs.h. / См. worker_vfs.h. */
FVM_Result fvm_styxrpc_worker_channel_open(FVM_Context *context, unsigned argc,
    const FVM_Value *args, FVM_Value *out)
{
    FVM_Value object;
    WorkerVfs *vfs;
    if (fvm_get_global(context, "vfs", &object) != FVM_OK || object.type != FVM_VALUE_OBJECT)
    {
        return FVM_UNSUPPORTED;
    }
    vfs = fvm_userdata_get_bound(context, object.object, release);
    if (!vfs || !vfs->binding.client)
    {
        return FVM_UNSUPPORTED;
    }
    return vfs->files.named ? fvm_styxrpc_open_peer_channel(context, object.object, argc, args, out, &vfs->files) :
        fvm_styxrpc_open_named_channel(context, object.object, argc, args, out, &vfs->binding);
}


/* [GC:] EN/RU: See worker_vfs.h. / См. worker_vfs.h. */
FVM_Result fvm_styxrpc_worker_vfs(FVM_Context *worker, void *state)
{
    const FVM_StyxRpcPlayback *routes = state;
    WorkerVfs *vfs = calloc(1, sizeof(*vfs));
    FVM_Value value;
    FVM_Result status;
    int adopted = 0;
    if (!vfs)
    {
        return FVM_OUT_OF_MEMORY;
    }
    vfs->binding.client = routes->spec.session;
    if (routes->worker_scopes)
    {
        vfs->scope = reserve_scope(routes->worker_scopes);
        if (!vfs->scope)
        {
            free(vfs);
            return FVM_OUT_OF_MEMORY;
        }
        vfs->binding.program.pid = vfs->scope->pid;
        vfs->files.argument_bus = vfs->scope->bus;
    }
    strcpy(vfs->binding.cwd, "/");
    vfs->files.context = worker;
    vfs->files.session = vfs->binding.client;
    vfs->files.named = routes->named;
    vfs->files.refs = routes->refs;
    vfs->files.binding = &vfs->binding;

    fvm_value_undefined(&value);
    status = fvm_object_create(worker, &value.object);
    if (status == FVM_OK)
    {
        value.type = FVM_VALUE_OBJECT;
        /* [GC:] Keep native backing reachable even if script replaces both globals. */
        status = fvm_gc_pin(worker, value.object);
    }
    if (status == FVM_OK)
    {
        status = fvm_userdata_attach(worker, value.object, vfs, release);
        adopted = status == FVM_OK;
    }
    if (status == FVM_OK)
    {
        status = fvm_styxrpc_filesystem_mount_worker(worker, routes->spec.session, &vfs->filesystem);
    }
    if (status == FVM_OK)
    {
        status = fvm_filesystem_install(worker, "fs");
    }
    if (status == FVM_OK)
    {
        status = fvm_styxrpc_path_members(worker, value.object, &vfs->binding);
    }
    if (status == FVM_OK)
    {
        status = fvm_styxrpc_vfs_text_member(worker, value.object, &vfs->binding);
    }
    if (status == FVM_OK)
    {
        status = fvm_styxrpc_exec_member(worker, value.object, &vfs->binding);
    }
    if (status == FVM_OK)
    {
        status = fvm_styxrpc_call_members(worker, value.object, &vfs->binding);
    }
    if (status == FVM_OK)
    {
        status = fvm_styxrpc_status_member(worker, value.object, &vfs->binding);
    }
    if (status == FVM_OK)
    {
        status = fvm_styxrpc_sparse_members(worker, value.object);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(worker, value.object, "hexBytes", worker_hex_bytes, NULL, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(worker, value.object, "compressSWF", worker_compress_swf, NULL, NULL);
    }
    if (status == FVM_OK)
    {
        status = fvm_set_global(worker, "vfs", &value);
    }
    if (status == FVM_OK)
    {
        status = fvm_extensions_install(worker);
    }
    if (status == FVM_OK)
    {
        status = fvm_styxrpc_os_install(&vfs->files);
    }
    if (status == FVM_OK)
    {
        vfs->debug_task = fvm_debug_task_attach(routes->debug_tasks, worker);
    }
    if (!adopted)
    {
        release(vfs);
    }
    return status;
}
