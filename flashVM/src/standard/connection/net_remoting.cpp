/* Copyright (c) 2026 bhgv
 * EN: Batch NetConnection calls, submit AMF bodies through the host, and route replies on the owner.
 * RU: Собирать вызовы NetConnection, передавать AMF хосту и доставлять ответы владельцу.
 */
#include "net_remoting.hpp"
#include "rtmp_session.hpp"
#include "connections.hpp"
#include "../data/data_internal.hpp"
#include "../movieclip_storage.hpp"
#include "../super.hpp"
#include "../../avm1/target_scope.hpp"
#include "../../core/optional_method.hpp"
#include "../../core/property_lookup.hpp"
#include "flashvm/movieclip.h"
#include <cstring>
#include <new>

#define FVM_NET_REMOTING_CONNECTION_EDGE 0UL /* Traced destination object in a batch's private storage. */
#define FVM_NET_REMOTING_SOURCE_EDGE 1UL     /* Traced caller clip in the private storage. */
#define FVM_NET_REMOTING_RESPONDER_EDGE 2UL  /* First position for a traced responder. */
#define FVM_NET_REMOTING_MIN_HTTP_OK 200U    /* First transport success code. */
#define FVM_NET_REMOTING_END_HTTP_OK 300U    /* Exclusive upper bound of HTTP success codes. */


/* [GC:] EN: Own one queued or in-flight envelope. All VM pointers have traced storage edges.
 * RU: Владеть одним ожидающим или отправленным пакетом. Ссылки отслеживаются через storage. */
struct FVM_RemotingBatch
{
    FVM_RemotingBatch *next;      /* Next owner-queued batch, null once detached for submission. */
    FVM_Object *target;           /* [GC:] Transport receiver pinned by the queue or then the host. */
    FVM_Object *storage;          /* [GC:] Edges retained by target's resource result. */
    FVM_Object *connection;       /* [GC:] Destination taken from the first traced edge. */
    FVM_Object *source;           /* [GC:] Borrowed source clip retained by the second edge. */
    fvm_detail::string origin;    /* Copied source to detect clip replacement before submission. */
    unsigned long generation;     /* Connection generation at admission. */
    unsigned int http_status;     /* Optional HTTP status supplied before completion. */
    fvm_amf::Records calls;       /* Serialized actions in owner script order. */
    size_t bytes;                 /* Bounded total of call bodies and envelope names. */


    /* EN: Bind an empty batch to its owning objects before queue publication.
     * RU: Связать пустой пакет с объектами до помещения в очередь. */
    FVM_RemotingBatch(FVM_Object *receiver, FVM_Object *edges, FVM_Object *owner, FVM_Object *clip,
        const fvm_detail::string &uri, unsigned long epoch)
        : next(0), target(receiver), storage(edges), connection(owner), source(clip), origin(uri), generation(epoch),
          http_status(0), bytes(0)
    {
    }
};

namespace
{
using namespace fvm_movieclip_storage;


/* EN: Dispose the native batch once the target loses its last root.
 * RU: Удалить нативный пакет после потери последнего корня объекта-получателя. */
void release_batch(void *state)
{
    delete static_cast<FVM_RemotingBatch *>(state);
}


/* [GC:] EN: Recognize the generation that admitted batch, returning its borrowed state.
 * RU: Проверить поколение, принявшее batch, и вернуть заимствованное состояние. */
fvm_net::Connection *active(FVM_Context *context, const FVM_RemotingBatch &batch)
{
    fvm_net::Connection *state = fvm_net::connection(context, batch.connection);
    return state && state->generation == batch.generation ? state : 0;
}


/* [GC:] EN: Read the current source identity; unloaded host calls use the empty origin.
 * RU: Прочитать текущий источник. Вызов хоста без клипа использует пустой источник. */
fvm_detail::string source_name(FVM_Context *context, FVM_Object *source)
{
    FVM_Value location;
    if (source && fvm_movieclip_get_source(context, source, &location) == FVM_OK && location.type == FVM_VALUE_STRING)
    {
        return fvm_detail::string(location.string, fvm_string_size(location));
    }
    return fvm_detail::string();
}


/* [GC:] EN: Add a private receiver to the owner queue and pin all its managed edges.
 * RU: Создать закрытый получатель для очереди и удержать его управляемые ссылки. */
FVM_Result begin(FVM_Context *context, FVM_Object *owner, FVM_Object *source, const fvm_detail::string &origin,
    fvm_net::Connection &state, FVM_RemotingBatch **out)
{
    FVM_Object *target = 0, *storage = 0;
    FVM_Result result = fvm_object_create(context, &target);
    if (result == FVM_OK)
    {
        result = fvm_object_create(context, &storage);
    }
    if (result == FVM_OK)
    {
        result = fvm_data::initialize(context, target);
    }
    if (result != FVM_OK)
    {
        return result;
    }

    storage->indexed[FVM_NET_REMOTING_CONNECTION_EDGE] = object(owner);
    if (source)
    {
        storage->indexed[FVM_NET_REMOTING_SOURCE_EDGE] = object(source);
    }
    FVM_RemotingBatch *batch = new (std::nothrow) FVM_RemotingBatch(target, storage, owner, source, origin,
        state.generation);
    if (!batch)
    {
        return FVM_OUT_OF_MEMORY;
    }
    target->resource_kind = FVM_RESOURCE_NET_REMOTING_BATCH;
    target->resource_result = object(storage);
    target->resource_result_valid = true;
    target->resource = batch;
    target->release_resource = release_batch;
    const FVM_Result pinned = fvm_gc_pin(context, target);
    if (pinned != FVM_OK)
    {
        return pinned;
    }
    if (context->remoting_tail)
    {
        context->remoting_tail->next = batch;
    }
    else
    {
        context->remoting_head = batch;
    }
    context->remoting_tail = batch;
    ++context->remoting_count;
    *out = batch;
    return FVM_OK;
}


/* [GC:] EN: Release the owner queue's pin even if the request callback raises an error.
 * RU: Снять удержание очереди даже при ошибке обработчика запроса. */
class QueuePin
{
    FVM_Context *context_; /* Owner of the still-pinned target. */
    FVM_Object *target_;   /* [GC:] Borrowed until this scope drops the queue pin. */

  public:


    /* EN: Consume the queue pin at scope exit. / RU: Снять удержание при выходе. */
    QueuePin(FVM_Context *context, FVM_Object *target) : context_(context), target_(target)
    {
    }


    /* EN: Drop the queue pin. / RU: Снять удержание очереди. */
    ~QueuePin()
    {
        fvm_gc_unpin(context_, target_);
    }

  private:
    QueuePin(const QueuePin &);            /* One scope owns the pin. */
    QueuePin &operator=(const QueuePin &); /* One scope owns the pin. */
};


/* [GC:] EN: Notify a still-active connection of a transport error with no argument.
 * RU: Сообщить активному соединению об ошибке транспорта без аргументов. */
FVM_Result unavailable(FVM_Context *context, FVM_RemotingBatch &batch)
{
    return active(context, batch) ? fvm_object_call_optional_args(context, batch.connection, "onStatus", 0, 0) : FVM_OK;
}


/* [GC:] EN: Queue a batch using the original caller's origin while adapting the existing POST sink.
 * RU: Передать пакет существующему POST-транспорту с исходным происхождением вызывающего. */
FVM_Result submit(FVM_Context *context, FVM_RemotingBatch &batch)
{
    const QueuePin pin(context, batch.target);
    fvm_net::Connection *state = active(context, batch);
    if (!state || batch.calls.empty())
    {
        return FVM_OK;
    }
    if (source_name(context, batch.source) != batch.origin)
    {
        return unavailable(context, batch);
    }
    fvm_sol::Bytes body;
    const FVM_Result encoded = fvm_amf::encode(state->headers, batch.calls, body, state->encoding);
    if (encoded == FVM_OUT_OF_MEMORY)
    {
        return encoded;
    }
    if (encoded != FVM_OK)
    {
        return unavailable(context, batch);
    }
    const FVM_Value url = state->storage->properties.find("uri")->second;
    const FVM_AVM1DataHeader header = {"Content-Type", "application/x-amf"};
    const FVM_AVM1DataRequestInfo request = {sizeof(request), url.string, fvm_string_size(url), FVM_AVM1_DATA_POST,
        body.begin(), body.size(), &header, 1, 0};
    FVM_Value accepted;
    FVM_Result result;
    {
        const FVM_AVM1TargetScope target(context, batch.source, false);
        result = fvm_data::request(context, batch.target, url, &accepted, &request);
    }
    batch.calls.clear();
    return result == FVM_OK && !accepted.boolean ? unavailable(context, batch) : result;
}


}

namespace fvm_net
{


/* [GC:] EN/RU: See net_remoting.hpp. / См. net_remoting.hpp. */
FVM_Result remoting_call(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    self = fvm_super_receiver(context, self);
    Connection *state = connection(context, self);
    if (!state || state->storage->properties.find("uri")->second.type != FVM_VALUE_STRING || !count)
    {
        return FVM_OK;
    }
    if (state->rtmp)
    {
        return rtmp_call(context, *state, count, args);
    }
    const unsigned long generation = state->generation;
    FVM_Value name;
    FVM_Result result = fvm_exec_to_string(context, args, &name);
    if (result != FVM_OK || state->generation != generation)
    {
        return result;
    }

    const size_t length = fvm_string_size(name);
    if (!length || length > FVM_AMF_PACKET_MAX_NAME)
    {
        return FVM_OK;
    }
    fvm_amf::Record record;
    record.name = fvm_detail::string(name.string, length);
    record.required = false;
    result = fvm_amf::encode_arguments(context, state->encoding, count > 2 ? count - 2 : 0, count > 2 ? args + 2 : 0,
                                      FVM_AMF_PACKET_MAX_BYTES, true, record.body);
    if (result != FVM_OK || state->generation != generation)
    {
        return result == FVM_UNSUPPORTED ? FVM_OK : result;
    }

    FVM_Object *source = context->avm1_base_clip ? context->avm1_base_clip : context->swf_root;
    const fvm_detail::string origin = source_name(context, source);
    FVM_RemotingBatch *batch = context->remoting_tail;
    const size_t charge = length + record.body.size() + 16U;
    if (charge > FVM_AMF_PACKET_MAX_BYTES)
    {
        return FVM_OK;
    }
    if (!batch || batch->calls.size() == FVM_AMF_PACKET_MAX_CALLS ||
        charge > FVM_AMF_PACKET_MAX_BYTES - batch->bytes || batch->connection != self ||
        batch->generation != generation || batch->source != source || batch->origin != origin)
    {
        if (context->remoting_count == FVM_NET_REMOTING_MAX_BATCHES)
        {
            return FVM_OK;
        }
        result = begin(context, self, source, origin, *state, &batch);
        if (result != FVM_OK)
        {
            return result;
        }
    }

    const unsigned long position = FVM_NET_REMOTING_RESPONDER_EDGE + batch->calls.size();
    FVM_Value responder;
    fvm_value_undefined(&responder);
    if (count > 1 && args[1].type == FVM_VALUE_OBJECT)
    {
        responder = args[1];
    }
    batch->storage->indexed[position] = responder;
    batch->calls.push_back(record);
    batch->bytes += charge;
    return FVM_OK;
}


/* [GC:] EN/RU: See net_remoting.hpp. / См. net_remoting.hpp. */
FVM_Result remoting_header(FVM_Context *context, FVM_Object *self, unsigned int count, const FVM_Value *args,
    FVM_Value *out, void *)
{
    fvm_value_undefined(out);
    self = fvm_super_receiver(context, self);
    Connection *state = connection(context, self);
    if (!state || state->rtmp || state->storage->properties.find("uri")->second.type != FVM_VALUE_STRING || !count)
    {
        return FVM_OK;
    }
    const unsigned long generation = state->generation;
    FVM_Value name, flag, value;
    FVM_Result result = fvm_exec_to_string(context, args, &name);
    if (result != FVM_OK || state->generation != generation)
    {
        return result;
    }
    if (!fvm_string_size(name) || fvm_string_size(name) > FVM_AMF_PACKET_MAX_NAME)
    {
        return FVM_OK;
    }
    fvm_amf::Record record;
    record.name = fvm_detail::string(name.string, fvm_string_size(name));
    fvm_value_boolean(&flag, 1);
    if (count > 1)
    {
        result = fvm_exec_to_boolean(context, args + 1, &flag);
    }
    if (result != FVM_OK || state->generation != generation)
    {
        return result;
    }
    record.required = flag.boolean != 0;
    fvm_value_undefined(&value);
    value.type = FVM_VALUE_NULL;
    result = fvm_amf::encode_arguments(context, state->encoding, 1, count > 2 ? args + 2 : &value,
                                      FVM_NET_REMOTING_MAX_HEADERS_BYTES, false, record.body);
    if (result != FVM_OK || state->generation != generation)
    {
        return result == FVM_UNSUPPORTED ? FVM_OK : result;
    }

    fvm_amf::Records &headers = state->headers;
    size_t replaced = headers.size();
    size_t bytes = record.body.size() + record.name.size();
    for (size_t i = 0; i < headers.size(); ++i)
    {
        if (fvm_avm1_folded_name_equal(headers[i].name, record.name))
        {
            replaced = i;
        }
        else
        {
            bytes += headers[i].body.size() + headers[i].name.size();
        }
    }
    if (bytes <= FVM_NET_REMOTING_MAX_HEADERS_BYTES &&
        (replaced < headers.size() || headers.size() < FVM_AMF_PACKET_MAX_HEADERS))
    {
        headers.push_back(record);
        if (replaced + 1 < headers.size())
        {
            headers.erase(headers.begin() + replaced);
        }
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See net_remoting.hpp. / См. net_remoting.hpp. */
FVM_Result poll_remoting(FVM_Context *context, int &pending)
{
    unsigned int count = context->remoting_count;
    while (count && context->remoting_head)
    {
        FVM_RemotingBatch *batch = context->remoting_head;
        context->remoting_head = batch->next;
        if (!context->remoting_head)
        {
            context->remoting_tail = 0;
        }
        batch->next = 0;
        --context->remoting_count;
        --count;
        const FVM_Result result = submit(context, *batch);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (context->remoting_head)
    {
        pending = 1;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See net_remoting.hpp. / См. net_remoting.hpp. */
FVM_Result received_remoting(FVM_Context *context, FVM_Object *target, const void *bytes, size_t count,
    unsigned int phase)
{
    FVM_RemotingBatch *batch = static_cast<FVM_RemotingBatch *>(target->resource);
    Connection *state = active(context, *batch);
    if (!state)
    {
        return FVM_OK;
    }
    if (phase == FVM_AVM1_DATA_HTTP_STATUS)
    {
        batch->http_status = static_cast<unsigned int>(count);
        return FVM_OK;
    }
    if (phase == FVM_AVM1_DATA_FAILED ||
        (batch->http_status && (batch->http_status < FVM_NET_REMOTING_MIN_HTTP_OK ||
                               batch->http_status >= FVM_NET_REMOTING_END_HTTP_OK)))
    {
        return unavailable(context, *batch);
    }

    fvm_amf::Replies replies;
    FVM_Result result = fvm_amf::decode(context, state->storage, bytes, count, replies);
    if (result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED)
    {
        return FVM_OK;
    }
    for (size_t i = 0; result == FVM_OK && i < replies.size() && active(context, *batch); ++i)
    {
        const fvm_amf::Reply &reply = replies[i];
        if (!reply.call)
        {
            continue;
        }
        const unsigned long position = FVM_NET_REMOTING_RESPONDER_EDGE + reply.call - 1;
        const fvm_detail::map<unsigned long, FVM_Value>::const_iterator responder = batch->storage->indexed.find(position);
        if (responder != batch->storage->indexed.end() && responder->second.type == FVM_VALUE_OBJECT)
        {
            result = fvm_object_call_optional_args(context, responder->second.object,
                reply.error ? "onStatus" : "onResult", 1, &reply.value);
        }
    }
    return result;
}
}
