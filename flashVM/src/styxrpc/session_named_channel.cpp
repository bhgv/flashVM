/* Copyright (c) 2026 bhgv
 * EN: Expose one leased blocking StyxRPC channel as an ActionScript object.
 * RU: Представить блокирующий канал StyxRPC объектом ActionScript.
 */
#include "../core/numeric_constants.h"
#include "session_srecord.hpp"
#include "channel_identity.hpp"
#include "worker_vfs.h"
#include "../capi/userdata_internal.h"
#include "../core/runtime.hpp"
#include "../capi/channel_options.h"
#include "../capi/variable_refs.hpp"
#include "flashvm/userdata.h"
#include "flashvm/worker.h"
#include "flashvm/channel.h"
#include "styxrpc/named_cell.h"
#include "styxrpc/named_channel.h"
#include <stdlib.h>
#include <string.h>

extern "C"
{
#include "session_methods.h"
#include "managed_values.h"
#include "movie_load.h"
#include "wire_wait.h"
}

namespace
{
struct NamedHandle
{
    FVM_NamedRoute route;       /* Borrowed path binding and issuer until context destruction. */
    FVM_RecordMode mode;        /* Default receive projection. */
    StyxRpcVfsFile *file;        /* Owned channel enrollment, NULL after delete. */
    bool private_port;          /* Whether the enrollment came from a token. */
    unsigned char token[STYXRPC_CHANNEL_TOKEN]; /* Exact capability of a private port. */
};


/* EN: Consume the fid once, without protocol I/O during collection.
 * RU: Освободить fid один раз, без протокольного I/O во время сборки мусора. */
void close_handle(NamedHandle *handle, int deferred)
{
    styxrpc_vfs_close(handle->file, deferred);
    handle->file = NULL;
}


/* [GC:] EN: Drop an unreachable wrapper's fid and native state.
 * RU: Снять fid недостижимой обёртки и освободить её нативное состояние. */
void release(void *state)
{
    NamedHandle *handle = static_cast<NamedHandle *>(state);
    close_handle(handle, 1);
    free(handle);
}


/* EN: Retire this enrollment. Repeated delete is harmless.
 * RU: Снять участие этого объекта. Повторный delete допустим. */
FVM_Result delete_channel(FVM_Context *, FVM_Object *, unsigned argc,
    const FVM_Value *, FVM_Value *out, void *state)
{
    if (argc)
    {
        return FVM_INVALID_ARGUMENT;
    }
    close_handle(static_cast<NamedHandle *>(state), 0);
    fvm_value_undefined(out);
    return FVM_OK;
}


/* [ASINC] [GC:] EN: Send a copy or live descriptor, waiting for a queue slot or reader.
 * RU: Отправить копию или живой дескриптор, дождавшись слота буфера или чтения. */
FVM_Result send_channel(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    NamedHandle *handle = static_cast<NamedHandle *>(state);
    const unsigned modes = FVM_CHANNEL_COPY | FVM_CHANNEL_RECORD_MASK |
        (handle->private_port ? FVM_CHANNEL_NOWAIT : 0);
    const int flags = fvm_channel_as_flags(argc, args, 1, modes);
    if (!handle->file || flags < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char *frame;
    size_t size;
    FVM_Result encoded = fvm_record_encode_flags(context, handle->route, args, (unsigned)flags, &frame, &size);
    if (encoded != FVM_OK)
    {
        return encoded;
    }
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    StyxRpcNamedStop stop = worker ? fvm_styxrpc_worker_stopped : NULL;
    int accepted = 1;
    StyxRpcIoOutcome outcome = flags & FVM_CHANNEL_NOWAIT ?
        styxrpc_channel_try_send(handle->file, frame, size, &accepted, stop, worker) :
        styxrpc_named_send_until(handle->file, frame, size, stop, worker);
    free(frame);
    if (outcome != STYXRPC_IO_OK)
    {
        close_handle(handle, 0);
        return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_CANCELLED ?
            "named channel send cancelled" : "named channel send failed");
    }
    if (handle->private_port)
    {
        fvm_value_boolean(out, accepted);
    }
    else
    {
        fvm_value_undefined(out);
    }
    return FVM_OK;
}


/* [ASINC] [GC:] EN: Take a buffered frame or wait for a writer, then bind its leases.
 * RU: Взять кадр из буфера или дождаться записи, затем удержать принятые ссылки. */
FVM_Result recv_channel(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    NamedHandle *handle = static_cast<NamedHandle *>(state);
    const unsigned modes = FVM_CHANNEL_RECORD_MASK | (handle->private_port ? FVM_CHANNEL_NOWAIT : 0);
    const int flags = fvm_channel_as_flags(argc, args, 0, modes);
    if (!handle->file || flags < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char *frame;
    size_t size;
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    StyxRpcNamedStop stop = worker ? fvm_styxrpc_worker_stopped : NULL;
    StyxRpcIoOutcome outcome = flags & FVM_CHANNEL_NOWAIT ?
        styxrpc_channel_try_recv(handle->file, &frame, &size, stop, worker) :
        styxrpc_named_recv_until(handle->file, &frame, &size, stop, worker);
    if (outcome != STYXRPC_IO_OK)
    {
        close_handle(handle, 0);
        return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_CANCELLED ?
            "named channel recv cancelled" : "named channel recv failed");
    }
    if (!size)
    {
        fvm_value_undefined(out);
        return FVM_OK;
    }
    const FVM_RecordMode mode = fvm_record_projection(flags, handle->mode);
    FVM_Result result = fvm_record_decode(context, handle->route, mode, frame, size, out);
    if (result == FVM_OK)
    {
        bool body;
        const FVM_SUnified *view = fvm_record_view(context, out, &body);
        if (view && (view->tag == STYXRPC_NAMED_CELL_REF ||
            styxrpc_named_srecord_has_children(view->tag)) &&
            (size > STYXRPC_NAMED_CARRIER_MAX || styxrpc_named_carrier_class(frame, size) != 1))
        {
            StyxRpcVfsFile *lease = NULL;
            if (styxrpc_named_hold_record_until(handle->route.client, frame, size, &lease,
                worker ? fvm_styxrpc_worker_stopped : NULL, worker) != STYXRPC_IO_OK)
            {
                result = fvm_styxrpc_managed_fail(context, "named record could not retain its references");
            }
            else
            {
                result = fvm_record_keep_lease(context, out, &lease);
            }
            styxrpc_vfs_close(lease, 0);
        }
    }
    free(frame);
    return result;
}

#include "session_private_methods.inc"

/* [GC:] EN: Transfer the opened fid to a rooted wrapper, also retained by extracted methods.
 * RU: Передать открытый fid удерживаемой обёртке, доступной из извлечённых методов. */
FVM_Result wrap(FVM_Context *context, NamedHandle *handle, FVM_Value *out)
{
    static const char *const names[] = {"recv", "send", "delete"};
    static const FVM_NativeFunction calls[] = {recv_channel, send_channel, delete_channel};
    FVM_GCRootScope *roots;
    FVM_Result status = fvm_gc_roots_begin(context, &roots);
    if (status != FVM_OK)
    {
        release(handle);
        return status;
    }
    FVM_Value object;
    fvm_value_undefined(&object);
    status = fvm_object_create(context, &object.object);
    if (status == FVM_OK)
    {
        object.type = FVM_VALUE_OBJECT;
        status = fvm_gc_roots_add(roots, &object);
    }
    bool managed = false;
    if (status == FVM_OK)
    {
        status = fvm_userdata_attach(context, object.object, handle, release);
        managed = status == FVM_OK;
    }
    for (size_t i = 0; i < sizeof(names) / sizeof(*names) && status == FVM_OK; ++i)
    {
        status = fvm_object_define_method_rooted(context, object.object, names[i], calls[i], handle, object.object);
    }
    if (status == FVM_OK && !handle->private_port)
    {
        status = fvm_object_define_method_rooted(context, object.object, "close", delete_channel, handle, object.object);
    }
    if (status == FVM_OK && handle->private_port)
    {
        status = private_methods(context, object.object, handle);
    }
    if (status == FVM_OK)
    {
        *out = object;
    }
    else if (managed)
    {
        close_handle(handle, 0);
    }
    else
    {
        release(handle);
    }
    fvm_gc_roots_end(roots);
    return status;
}


/* [ASINC] [GC:] EN: Resolve args using the current cwd, then enroll on route.client.
 * RU: Разрешить args относительно текущего cwd и подключиться к каналу на route.client. */
FVM_Result open_channel(FVM_Context *context, const FVM_NamedRoute &route, unsigned argc,
    const FVM_Value *args, FVM_Value *out)
{
    char path[FVM_STYXRPC_ABSOLUTE_PATH];
    if (!route.client || (argc < 1 || argc > 3) ||
        !fvm_styxrpc_resolve_path(route.vfs, args, path) || !styxrpc_named_path(path))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned slots = 0;
    FVM_RecordMode mode = FVM_RECORD_MIXED;
    if (argc >= 3 && !fvm_record_mode(args + 2, &mode))
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (argc >= 2)
    {
        if (args[1].type != FVM_VALUE_NUMBER ||
            !(args[1].number >= 0 && args[1].number <= STYXRPC_NAMED_SLOTS))
        {
            return FVM_INVALID_ARGUMENT;
        }
        slots = static_cast<unsigned>(args[1].number);
        if (slots != args[1].number)
        {
            return FVM_INVALID_ARGUMENT;
        }
    }
    NamedHandle *handle = static_cast<NamedHandle *>(calloc(1, sizeof(*handle)));
    if (!handle)
    {
        return FVM_OUT_OF_MEMORY;
    }
    handle->route = route;
    handle->mode = mode;
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    StyxRpcNamedStop stop = worker ? fvm_styxrpc_worker_stopped : NULL;
    StyxRpcIoOutcome opened =
        styxrpc_named_open_srecord_until(route.client, path, slots, &handle->file, stop, worker);
    if (opened != STYXRPC_IO_OK)
    {
        free(handle);
        return fvm_styxrpc_managed_fail(context, opened == STYXRPC_IO_CANCELLED ?
            "named channel open cancelled" : "named channel could not be opened");
    }
    return wrap(context, handle, out);
}

#include "session_private_channel.inc"
}

/* EN/RU: See channel_identity.hpp. / См. channel_identity.hpp. */
bool fvm_styxrpc_channel_instance(FVM_Context *context, FVM_Object *object)
{
    return fvm_userdata_get_bound(context, object, release) != 0;
}


/* EN/RU: See channel_identity.hpp. / См. channel_identity.hpp. */
FVM_Result fvm_styxrpc_channel_open(FVM_Context *context, unsigned int argc, const FVM_Value *args, FVM_Value *out)
{
    const FVM_StyxRpcMovies *movies = context->styxrpc_movies;
    if (!movies || !movies->binding)
    {
        return fvm_styxrpc_worker_channel_open(context, argc, args, out);
    }
    const FVM_NamedRoute route = {movies->binding, movies->named ? movies->named : movies->binding->client,
        movies->named ? movies->refs : NULL};
    return open_channel(context, route, argc, args, out);
}


/* EN/RU: See session_methods.h. / См. session_methods.h. */
extern "C" void fvm_styxrpc_private_channel_bind(FVM_Context *context, int available)
{
    context->channel_constructor = available ? open_private : NULL;
}


/* [ASINC] [GC:] EN/RU: See session_methods.h. / См. session_methods.h. */
extern "C" FVM_Result fvm_styxrpc_open_named_channel(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_StyxRpcSession *session = static_cast<FVM_StyxRpcSession *>(state);
    const FVM_NamedRoute route = {session, session->client, NULL};
    return open_channel(context, route, argc, args, out);
}


/* [ASINC] [GC:] EN/RU: See session_methods.h. / См. session_methods.h. */
extern "C" FVM_Result fvm_styxrpc_open_peer_channel(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_StyxRpcMovies *movies = static_cast<FVM_StyxRpcMovies *>(state);
    const FVM_NamedRoute route = {movies->binding, movies->named, movies->refs};
    return open_channel(context, route, argc, args, out);
}
