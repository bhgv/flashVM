/* Copyright (c) 2026 bhgv
 * EN: Share an on-demand standalone Styx channel service among a movie's native workers.
 * RU: Общая локальная служба каналов Styx для фильма и его нативных потоков с запуском по требованию.
 */
#include "session_named_values.hpp"
#include "movie_load.h"
#include "../core/runtime.hpp"
#include "flashvm/extensions.h"
#include "flashvm/styxrpc_channel.h"

extern "C"
{
#include "session_methods.h"
#include "worker_vfs.h"
}

#ifdef FVM_STYXRPC_LOCAL_CHANNELS
#include "styxrpc/named_cell.h"
#include "styxrpc/named_peer.h"
#include "msize_config.h"
#include "../../ports/channel_sync.h"
#include "../../ports/network_port.h"
#include <new>

#define FVM_LOCAL_CHANNEL_MSIZE 16384U /* Requested maximum complete Styx message, in bytes. */
#define FVM_LOCAL_CHANNEL_TIMEOUT 5000U /* Mount and finite I/O budget in milliseconds. */
#define FVM_LOCAL_CHANNEL_TAGS (FVM_ASYNC_MAX_TASKS + 2U) /* Owner and worker traffic on the shared mount. */

struct FVM_StyxLocalChannels
{
    FVM_PortSync *sync;             /* Serializes lazy startup across the owner and workers. */
    StyxRpcNamedRegistry *registry; /* Owned until all service fids retire. */
    StyxRpcNamedPeer *peer;         /* Owns the client mount and the native server. */
    FVM_StyxRpcSession binding;     /* Stable route for cells. No script VFS is published. */
};

namespace
{
/* EN: Obtain n random bytes for the registry's opaque capabilities.
 * RU: Получить n случайных байтов для непрозрачных полномочий реестра. */
int local_entropy(void *, unsigned char *bytes, size_t n)
{
    return fvm_port_secure_random(bytes, n);
}


/* EN: Return the local client, starting its service once under the setup lock.
 * If setup fails, leave a clean state for another attempt.
 * RU: Вернуть клиента, запустив службу однократно под блокировкой настройки.
 * При ошибке освободить частичное состояние для повторного вызова. */
StyxClient *local_client(FVM_StyxLocalChannels *local)
{
    fvm_port_sync_lock(local->sync);
    if (!local->binding.client)
    {
        StyxRpcNamedRegistry *registry = styxrpc_named_registry(NULL, NULL, NULL, NULL);
        StyxRpcNamedPeer *peer = NULL;
        if (registry && styxrpc_named_cells_enable(registry, local_entropy, NULL))
        {
            peer = styxrpc_named_peer_local(registry, styxconfiguredmsize(FVM_LOCAL_CHANNEL_MSIZE),
                FVM_LOCAL_CHANNEL_TIMEOUT, FVM_LOCAL_CHANNEL_TAGS);
        }
        if (peer)
        {
            local->registry = registry;
            local->peer = peer;
            local->binding.client = styxrpc_named_peer_client(peer);
        }
        else
        {
            styxrpc_named_destroy(registry);
        }
    }
    StyxClient *client = local->binding.client;
    fvm_port_sync_unlock(local->sync);
    return client;
}


/* [GC:] EN: Install Channel and the worker record codec in this context.
 * State is borrowed. The root keeps it until the last worker joins.
 * RU: Установить Channel и кодек записей потоков. State заимствуется.
 * Корневой контекст удерживает его до завершения последнего потока. */
FVM_Result attach(FVM_Context *context, void *state)
{
    FVM_Result status = fvm_extensions_install(context);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_AsyncWorkerSetup setup = {};
    setup.state = state;
    setup.install = attach;
    setup.mode = context->execution_mode.mode;
    setup.record_codec = &fvm_styxrpc_worker_record_codec;
    context->local_channels = static_cast<FVM_StyxLocalChannels *>(state);
    fvm_styxrpc_private_channel_bind(context, 1);
    fvm_async_worker_setup(context, &setup);
    return FVM_OK;
}


/* EN: Consume the owned service after all contexts and fids have retired.
 * RU: Освободить службу после завершения всех контекстов и закрытия fid. */
void release(FVM_StyxLocalChannels *local)
{
    styxrpc_named_peer_destroy(local->peer);
    styxrpc_named_destroy(local->registry);
    fvm_port_sync_destroy(local->sync);
    delete local;
}
}
#endif


/* EN/RU: See flashvm/styxrpc_channel.h. / См. flashvm/styxrpc_channel.h. */
extern "C" FVM_Result fvm_styxrpc_local_channels(FVM_Context *context)
{
#ifdef FVM_STYXRPC_LOCAL_CHANNELS
    if (!context || context->destroying || context->gc_collecting || context->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (context->local_channels)
    {
        return FVM_OK;
    }
    if (context->styxrpc_movies || context->async_setup.install || context->async_setup.record_codec)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_StyxLocalChannels *local = new (std::nothrow) FVM_StyxLocalChannels();
    if (!local)
    {
        return FVM_OUT_OF_MEMORY;
    }
    local->sync = fvm_port_sync_create();
    if (!local->sync)
    {
        delete local;
        return FVM_OUT_OF_MEMORY;
    }
    const FVM_Result result = attach(context, local);
    if (result == FVM_OK)
    {
        context->release_local_channels = release;
    }
    else
    {
        release(local);
    }
    return result;
#else
    (void)context;
    return FVM_UNSUPPORTED;
#endif
}


/* EN/RU: See session_named_values.hpp. / См. session_named_values.hpp. */
FVM_Result fvm_styxrpc_private_route(FVM_Context *context, FVM_NamedRoute &out)
{
    FVM_StyxRpcMovies *movies = context->styxrpc_movies;
    if (movies && movies->named)
    {
        const FVM_NamedRoute route = {movies->binding, movies->named, movies->refs};
        out = route;
        return FVM_OK;
    }
#ifdef FVM_STYXRPC_LOCAL_CHANNELS
    FVM_StyxLocalChannels *local = context->local_channels;
    if (local)
    {
        StyxClient *client = local_client(local);
        if (!client)
        {
            return FVM_ERROR;
        }
        const FVM_NamedRoute route = {&local->binding, client, NULL};
        out = route;
        return FVM_OK;
    }
#endif
    return FVM_UNSUPPORTED;
}
