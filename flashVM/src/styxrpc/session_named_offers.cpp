/* Copyright (c) 2026 bhgv
 * [GC:] EN: Carry a detached replacement proposal to the exact class owner,
 * where a checked value can be committed against the proposal's revision.
 * RU: Передавать предложение замены владельцу точного класса, который может
 * записать проверенное значение с учётом ревизии предложения.
 */
#include "session_named_offers.hpp"
#include "session_named_class.hpp"
#include "session_named_members.hpp"
#include "session_named_member_data.hpp"
#include "../capi/local_cells.hpp"
#include "../capi/local_class_cell.hpp"
#include "../core/object_root_scope.hpp"
#include "flashvm/serialization.h"
#include "flashvm/worker.h"
#include <cstdlib>
#include <cstring>
#include <new>

extern "C"
{
#include "managed_values.h"
#include "wire_wait.h"
}

#ifdef STYXRPC_HAS_CELL_OFFERS
namespace
{


/* EN: Identify one received proposal by its retained native cell and revision.
 * RU: Идентифицировать принятое предложение по удерживаемой ячейке и ревизии. */
struct Offer
{
    FVM_LocalCell *cell; /* Owned lease independent of the Ref that received the offer. */
    uint64_t revision;  /* Exact sampled registry revision. */
};


/* EN: Release a proposal receipt without entering another VM.
 * RU: Освободить предложение без входа в другую VM. */
void release_offer(void *state)
{
    Offer *offer = static_cast<Offer *>(state);
    fvm_local_cell_release(offer->cell);
    delete offer;
}


/* [GC:] EN: Associate a decoded value with a receipt which owns a native lease.
 * Outputs stay untouched if either managed allocation fails.
 * RU: Связать декодированное значение с предложением, владеющим нативной арендой.
 * При ошибке выделения выход сохраняется. */
FVM_Result wrap_offer(FVM_Context *context, FVM_LocalCell *cell, uint64_t revision,
                      const FVM_Value &value, FVM_Value *out)
{
    FVM_ObjectRootScope root_value(context, value.type == FVM_VALUE_OBJECT ? value.object : NULL);
    FVM_Object *object = NULL;
    FVM_Result status = fvm_object_create(context, &object);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, object);
    Offer *offer = new (std::nothrow) Offer;
    if (!offer)
    {
        return FVM_OUT_OF_MEMORY;
    }
    status = fvm_local_cell_retain(cell);
    if (status != FVM_OK)
    {
        delete offer;
        return status;
    }
    offer->cell = cell;
    offer->revision = revision;
    object->resource_kind = FVM_RESOURCE_OBJECT;
    object->resource = offer;
    object->release_resource = release_offer;
    status = fvm_object_set(context, object, "value", &value);
    if (status == FVM_OK)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = object;
    }
    return status;
}


/* [ASINC] [GC:] EN: Receive the pending proposal through the exact creator route.
 * The detached data has no issuing ABC bindings. Empty returns null.
 * RU: Принять ожидающее предложение через точный маршрут создателя.
 * Отделённые данные не получают привязок ABC. Пустая очередь даёт null. */
FVM_Result recv_offer(FVM_Context *context, FVM_Object *self, unsigned argc,
                     const FVM_Value *, FVM_Value *out, void *)
{
    FVM_LocalCell *cell = self ? fvm_local_ref_backing(*self) : NULL;
    if (argc || !cell)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ObjectRootScope receiver(context, self);
    uint64_t revision;
    unsigned char *frame;
    size_t size;
    const FVM_Result status = fvm_class_cell_recv_offer(*cell, revision, frame, size);
    if (status != FVM_OK)
    {
        return fvm_styxrpc_managed_fail(context, "cannot receive a class cell offer");
    }
    if (!revision)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_NULL;
        return FVM_OK;
    }
    FVM_Value value;
    const FVM_Result decoded = fvm_named_class_data(context, frame + 1, size - 1, &value);
    std::free(frame);
    return decoded == FVM_OK ? wrap_offer(context, cell, revision, value, out) : decoded;
}


/* [ASINC] [GC:] EN: Commit args[1] through the issuer only for the exact
 * args[0] receipt's cell and revision. A different class raises TypeError.
 * RU: Записать args[1] через создателя для точной ячейки и ревизии args[0].
 * Несовместимый класс даёт TypeError. */
FVM_Result commit_offer(FVM_Context *context, FVM_Object *self, unsigned argc,
                       const FVM_Value *args, FVM_Value *out, void *)
{
    FVM_LocalCell *cell = self ? fvm_local_ref_backing(*self) : NULL;
    if (argc != 2 || !cell || args[0].type != FVM_VALUE_OBJECT ||
        args[0].object->release_resource != release_offer)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const Offer &offer = *static_cast<const Offer *>(args[0].object->resource);
    if (offer.cell != cell)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ObjectRootScope receiver(context, self);
    bool applied = false;
    const FVM_Result status = fvm_class_cell_commit_offer(context, *cell, offer.revision, args[1], applied);
    if (status == FVM_OK)
    {
        fvm_value_boolean(out, applied);
    }
    return status;
}


/* EN: Sample the current revision, then submit over a temporary attached fid.
 * Protocol refusal never invalidates the Ref's own read and write fid.
 * RU: Прочитать ревизию и отправить через временный fid. При отказе собственный
 * fid ссылки остаётся пригодным для чтения и записи. */
StyxRpcIoOutcome submit_offer(FVM_Context *context, const FVM_NamedCell &proxy,
                             const unsigned char *frame, size_t size, int &queued)
{
    FVM_Worker *worker = NULL;
    fvm_worker_current(context, &worker);
    const StyxRpcNamedStop stop = worker ? fvm_styxrpc_worker_stopped : NULL;
    uint64_t revision;
    unsigned char *sample;
    size_t sample_size;
    StyxRpcIoOutcome status = styxrpc_cell_sample_until(proxy.route.client, proxy.token,
        &revision, &sample, &sample_size, stop, worker);
    if (status != STYXRPC_IO_OK)
    {
        return status;
    }
    std::free(sample);
    StyxRpcVfsFile *file = NULL;
    status = styxrpc_cell_attach_until(proxy.route.client, proxy.token, &file, stop, worker);
    if (status == STYXRPC_IO_OK)
    {
        status = styxrpc_cell_offer(file, revision, frame, size, &queued);
        styxrpc_vfs_close(file, 1);
    }
    return status;
}


/* [ASINC] [GC:] EN: Offer one portable Object or Array at the current revision.
 * Return whether the registry queued it. The owner's commit determines the result.
 * RU: Предложить переносимый Object или Array для текущей ревизии.
 * Результат сообщает только о постановке. Замену выполняет владелец. */
FVM_Result offer_value(FVM_Context *context, FVM_Object *self, unsigned argc,
                       const FVM_Value *args, FVM_Value *out, void *)
{
    FVM_NamedCell *proxy = self ? fvm_named_offer_cell(*self) : NULL;
    if (argc != 1 || !proxy || !fvm_named_plain_container(args[0]))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ObjectRootScope receiver(context, self);
    FVM_ObjectRootScope value(context, args[0].object);
    unsigned char *body;
    size_t size;
    const FVM_Result encoded = fvm_local_snapshot(context, args, &body, &size, true);
    if (encoded != FVM_OK)
    {
        return encoded;
    }
    if (size >= STYXRPC_NAMED_MAX)
    {
        fvm_serialized_free(body);
        return FVM_UNSUPPORTED;
    }
    unsigned char *frame = static_cast<unsigned char *>(std::malloc(size + 1));
    if (!frame)
    {
        fvm_serialized_free(body);
        return FVM_OUT_OF_MEMORY;
    }
    frame[0] = STYXRPC_NAMED_VALUE;
    std::memcpy(frame + 1, body, size);
    fvm_serialized_free(body);
    int queued;
    const StyxRpcIoOutcome status = submit_offer(context, *proxy, frame, size + 1, queued);
    std::free(frame);
    if (status != STYXRPC_IO_OK)
    {
        return fvm_styxrpc_managed_fail(context, status == STYXRPC_IO_UNCERTAIN ?
            "class cell offer is uncertain" : "cannot offer a graph to this cell");
    }
    fvm_value_boolean(out, queued);
    return FVM_OK;
}

}
#endif


/* [GC:] EN/RU: See session_named_offers.hpp. / См. session_named_offers.hpp. */
FVM_Result fvm_named_peer_offer_methods(FVM_Context *context, FVM_Object *ref)
{
#ifdef STYXRPC_HAS_CELL_OFFERS
    return fvm_object_define_method_rooted(context, ref, "offer", offer_value, NULL, ref);
#else
    (void)context;
    (void)ref;
    return FVM_OK;
#endif
}


/* [GC:] EN/RU: See session_named_offers.hpp. / См. session_named_offers.hpp. */
FVM_Result fvm_named_owner_offer_methods(FVM_Context *context, FVM_Object *ref)
{
#ifdef STYXRPC_HAS_CELL_OFFERS
    const FVM_Result status = fvm_object_define_method_rooted(context, ref, "recvOffer", recv_offer, NULL, ref);
    return status == FVM_OK ? fvm_object_define_method_rooted(context, ref, "commitOffer", commit_offer, NULL, ref) : status;
#else
    (void)context;
    (void)ref;
    return FVM_OK;
#endif
}
