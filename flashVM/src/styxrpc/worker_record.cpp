/* Copyright (c) 2026 bhgv
 * EN: Hold live UniBus references on the paired Styx session during a worker handoff.
 * RU: Удерживать живые ссылки UniBus на парной сессии Styx при передаче потоку.
 */
#include "session_srecord.hpp"
#include "../core/transfer_resource.hpp"
#include "movie_load.h"
#include "flashvm/worker.h"
#include <cstdlib>

extern "C"
{
#include "managed_values.h"
#include "wire_wait.h"
}

namespace
{
/* [GC:] EN: Encode value and obtain a fresh transit lease from the issuer. The
 * caller owns the returned bytes and lease. Failure leaves all outputs alone.
 * RU: Закодировать value и получить собственную аренду от владельца. Байты и
 * аренда переходят вызывающему. При ошибке выходы не меняются. */
FVM_Result encode(FVM_Context *context, const FVM_Value *value, unsigned char **wire,
    size_t *size, void **lease)
{
    const FVM_StyxRpcMovies *movies = context->styxrpc_movies;
    if (!movies || !movies->named)
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_NamedRoute route = {movies->binding, movies->named, movies->refs};
    unsigned char *bytes;
    size_t extent;
    FVM_Result result = fvm_record_encode(context, route, value, false, &bytes, &extent);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    StyxRpcVfsFile *hold = NULL;
    const StyxRpcIoOutcome outcome = styxrpc_named_hold_record_until(route.client, bytes, extent, &hold,
        worker ? fvm_styxrpc_worker_stopped : NULL, worker);
    if (outcome != STYXRPC_IO_OK)
    {
        std::free(bytes);
        return fvm_styxrpc_managed_fail(context, outcome == STYXRPC_IO_CANCELLED ?
            "worker record publication cancelled" : "cannot hold references for the worker");
    }
    *wire = bytes;
    *size = extent;
    *lease = hold;
    return FVM_OK;
}


/* [GC:] EN: Decode the borrowed record, giving each received reference its own lease.
 * RU: Декодировать заимствованную запись, выдав каждой принятой ссылке свою аренду. */
FVM_Result decode(FVM_Context *context, const unsigned char *wire, size_t size, FVM_Value *out)
{
    const FVM_StyxRpcMovies *movies = context->styxrpc_movies;
    if (!movies || !movies->named)
    {
        return FVM_UNSUPPORTED;
    }
    const FVM_NamedRoute route = {movies->binding, movies->named, movies->refs};
    FVM_Result result = fvm_record_decode(context, route, FVM_RECORD_MIXED, wire, size, out);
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
const FVM_WorkerRecordCodec fvm_styxrpc_worker_record_codec = {encode, decode, release};
