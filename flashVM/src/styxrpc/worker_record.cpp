/* Copyright (c) 2026 bhgv
 * EN: Exchange worker inputs and results in a single-record private Styx queue.
 * RU: Передавать вход и результат потока в частной очереди Styx на одну запись.
 */
#include "session_srecord.hpp"
#include "../core/transfer_resource.hpp"
#include "flashvm/worker.h"
#include <cstdlib>

extern "C"
{
#include "managed_values.h"
#include "wire_wait.h"
}

namespace
{
/* EN: Frame the borrowed graph snapshot using the shared UniBus codec.
 * Return owned wire on success. The snapshot itself stays with its caller.
 * RU: Обрамить заимствованный снимок графа общим кодеком UniBus.
 * При успехе выдать собственные байты, снимок остаётся у вызывающего. */
FVM_Result snapshot_record(const unsigned char *snapshot, size_t length, unsigned char **wire, size_t *size)
{
    size_t extent;
    if (fvm_sunified_write(STYXRPC_NAMED_VALUE, snapshot, length, NULL, 0, &extent) != FVM_S_OK)
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char *bytes = static_cast<unsigned char *>(std::malloc(extent));
    if (!bytes)
    {
        return FVM_OUT_OF_MEMORY;
    }
    if (fvm_sunified_write(STYXRPC_NAMED_VALUE, snapshot, length, bytes, extent, &extent) != FVM_S_OK)
    {
        std::free(bytes);
        return FVM_INVALID_ARGUMENT;
    }
    *wire = bytes;
    *size = extent;
    return FVM_OK;
}


/* [GC:] EN: Frame the provided snapshot or encode value with session references.
 * Publish to a one-record private queue. Success transfers its one fid to enrollment.
 * RU: Обрамить снимок либо закодировать value со ссылками сессии.
 * Положить запись в частную очередь на одно сообщение и выдать её fid. */
FVM_Result publish(FVM_Context *context, const FVM_Value *value, const unsigned char *snapshot,
    size_t length, void **enrollment)
{
    FVM_NamedRoute route;
    FVM_Result result = fvm_styxrpc_private_route(context, route);
    if (result != FVM_OK)
    {
        return result;
    }
    unsigned char *bytes;
    size_t extent;
    result = snapshot ? snapshot_record(snapshot, length, &bytes, &extent) :
        fvm_record_encode(context, route, value, false, &bytes, &extent);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    StyxRpcNamedStop stop = worker ? fvm_styxrpc_worker_stopped : NULL;
    StyxRpcVfsFile *port = NULL;
    unsigned char token[STYXRPC_CHANNEL_TOKEN];
    StyxRpcIoOutcome outcome = styxrpc_channel_private_until(route.client, 1, NULL, token, &port, stop, worker);
    if (outcome == STYXRPC_IO_OK)
    {
        outcome = styxrpc_named_send_until(port, bytes, extent, stop, worker);
    }
    std::free(bytes);
    if (outcome != STYXRPC_IO_OK)
    {
        styxrpc_vfs_close(port, 1);
        return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_CANCELLED ?
            "worker record publication cancelled" : "cannot send the worker record");
    }
    *enrollment = port;
    return FVM_OK;
}


/* EN: Take the worker record from its owned fid through Styx Tread. The receiver
 * owns the bytes and leaves the fid alive until its references are bound.
 * RU: Получить запись потока со своего fid через Styx Tread. Получатель владеет
 * байтами и сохраняет fid, пока не закрепит свои ссылки. */
FVM_Result take(FVM_Context *context, void *enrollment, unsigned char **bytes, size_t *size)
{
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    const StyxRpcIoOutcome outcome = styxrpc_named_recv_until(static_cast<StyxRpcVfsFile *>(enrollment),
        bytes, size, worker ? fvm_styxrpc_worker_stopped : NULL, worker);
    if (outcome != STYXRPC_IO_OK)
    {
        return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_CANCELLED ?
            "worker record read cancelled" : "cannot receive the worker record");
    }
    return FVM_OK;
}


/* [GC:] EN: Decode the borrowed record, giving each received reference its own lease.
 * RU: Декодировать заимствованную запись, выдав каждой принятой ссылке свою аренду. */
FVM_Result decode(FVM_Context *context, const unsigned char *wire, size_t size, FVM_Value *out)
{
    FVM_NamedRoute route;
    FVM_Result result = fvm_styxrpc_private_route(context, route);
    if (result != FVM_OK)
    {
        return result;
    }
    result = fvm_record_decode(context, route, FVM_RECORD_MIXED, wire, size, out);
    if (result == FVM_OK)
    {
        /* S-record views may contain descriptors that have not yet been decoded. */
        bool body;
        if (fvm_record_view(context, out, &body) && !body)
        {
            FVM_Worker *worker = NULL;
            fvm_worker_current(context, &worker);
            StyxRpcVfsFile *hold = NULL;
            if (styxrpc_named_hold_record_until(route.client, wire, size, &hold,
                worker ? fvm_styxrpc_worker_stopped : NULL, worker) != STYXRPC_IO_OK)
            {
                return FVM_ERROR;
            }
            result = fvm_record_keep_lease(context, out, &hold);
            styxrpc_vfs_close(hold, 1);
        }
    }
    return result;
}


/* EN: Defer clunk so the caller may release the transit lease during GC.
 * RU: Отложить clunk, чтобы вызывающий мог освободить аренду во время GC. */
void release(void *lease)
{
    styxrpc_vfs_close(static_cast<StyxRpcVfsFile *>(lease), 1);
}
}

extern "C"
const FVM_WorkerRecordCodec fvm_styxrpc_worker_record_codec = {publish, take, decode, release};
