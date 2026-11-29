/* Copyright (c) 2026 bhgv
 * [ASINC] [GC:] EN: Carry portable values and exact export references over typed byte channels.
 * RU: Передавать значения и точные ссылки по типизированным байтовым каналам.
 */
#include "session_module_refs.hpp"
#include "channel_local.h"
#include "../avm1/handlers/support.hpp"
#include "../capi/channel_options.h"
#include "../capi/variable_refs.hpp"
#include "../core/object_root_scope.hpp"
#include "styxrpc/named_cell.h"
#include <cstdlib>
#include <cstring>

extern "C"
{
#include "movie_load.h"
#include "session_methods.h"
}

namespace
{


/* EN: Borrow the same paired scope and ordinary mount as the enclosing SWF.
 * RU: Заимствовать область пары и обычное подключение текущего SWF. */
FVM_NamedRoute route(FVM_StyxRpcMovies *movies)
{
    const FVM_NamedRoute result = {movies->binding, NULL, movies->refs};
    return result;
}


/* EN: Borrow only an open typed channel with one array of byte per message.
 * RU: Заимствовать только открытый типизированный канал с массивом byte в сообщении. */
bool typed_carrier(FVM_Context *context, const FVM_Value &value)
{
    const StyxRpcChannelQueue *local = fvm_styxrpc_local_channel_queue(context, &value);
    if (local)
    {
        return !std::strcmp(local->grant.shape, "(a[y])");
    }
    const FVM_StyxRemoteChannel *remote = fvm_styxrpc_channel_lookup(context, value.object);
    return remote && remote->set && !std::strcmp(remote->grant.shape, "(a[y])");
}


/* EN: Keep an encoded frame until it is copied to an AS Array.
 * RU: Удерживать кодированный кадр до копирования в Array языка AS. */
struct EncodedFrame
{
    unsigned char *bytes; /* Owned by this stack frame after a successful encode. */
    size_t size;          /* Exact byte count in bytes. */


    /* EN: Initialize both outputs for failure paths. / RU: Инициализировать выходы для ошибок. */
    EncodedFrame() : bytes(NULL), size(0) {}


    /* EN: Drop any completed encoding. / RU: Освободить завершённое кодирование. */
    ~EncodedFrame() { free(bytes); }
};


/* EN: Check the required value and optional NOWAIT/COPY bit flags.
 * RU: Проверить обязательное значение и необязательные биты NOWAIT/COPY. */
int send_flags(unsigned argc, const FVM_Value *args)
{
    if (argc == 1)
    {
        return 0;
    }
    const int maximum = FVM_CHANNEL_NOWAIT | FVM_CHANNEL_COPY;
    if (argc != 2 || args[1].type != FVM_VALUE_NUMBER ||
        !(args[1].number >= 0 && args[1].number <= maximum))
    {
        return -1;
    }
    const int mode = static_cast<int>(args[1].number);
    return mode == args[1].number ? mode : -1;
}


/* [GC:] EN: Encode one carrier-compatible value or mixed graph, then send it.
 * The original publication must stay live through use by the other VM.
 * RU: Закодировать допустимое значение или смешанный граф и отправить его.
 * Исходная публикация должна оставаться действующей до завершения обращений. */
FVM_Result send(FVM_Context *context, FVM_Object *self, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    const int flags = send_flags(argc, args);
    if (!self || self->resource_kind != FVM_RESOURCE_STYXRPC_REF_CHANNEL || flags < 0 ||
        ((flags & FVM_CHANNEL_COPY) && fvm_is_variable_ref(args)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    const FVM_NamedRoute binding = route(static_cast<FVM_StyxRpcMovies *>(state));
    EncodedFrame frame;
    FVM_Result status = flags & FVM_CHANNEL_COPY ? FVM_NOT_FOUND :
        fvm_named_encode_structured(context, binding, args, false, &frame.bytes, &frame.size);
    if (status == FVM_NOT_FOUND)
    {
        status = fvm_named_encode(context, binding, args, &frame.bytes, &frame.size);
    }
    if (status != FVM_OK)
    {
        return status;
    }
    if (!styxrpc_named_carrier_value(frame.bytes, frame.size))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_ExecutionRoots roots(context, frame.size + 2);
    for (size_t i = 0; i < frame.size; ++i)
    {
        fvm_value_number(&roots.values[i], frame.bytes[i]);
    }
    FVM_Value *packet = &roots.values[frame.size];
    status = fvm_exec_literal_array(context, static_cast<unsigned>(frame.size), roots.values.begin(), packet);
    if (status == FVM_OK)
    {
        fvm_value_number(packet + 1, flags & FVM_CHANNEL_NOWAIT);
        status = fvm_object_call(context, self->resource_result.object, "send", argc, packet, out);
    }
    return status;
}


/* [GC:] EN: Decode one portable frame and attach its admitted exact references.
 * Return the carrier's undefined when the optional probe found no value.
 * RU: Разобрать переносимый кадр и присоединить допустимые точные ссылки.
 * При пустой пробе сохранить undefined от канала-носителя. */
FVM_Result recv(FVM_Context *context, FVM_Object *self, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    if (!self || self->resource_kind != FVM_RESOURCE_STYXRPC_REF_CHANNEL || fvm_channel_as_mode(argc, args, 0) < 0)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value packet;
    FVM_Result status = fvm_object_call(context, self->resource_result.object, "recv", argc, args, &packet);
    if (status != FVM_OK)
    {
        return status;
    }
    if (packet.type == FVM_VALUE_UNDEFINED)
    {
        *out = packet;
        return FVM_OK;
    }
    FVM_ObjectRootScope keep(context, packet.type == FVM_VALUE_OBJECT ? packet.object : NULL);
    unsigned char bytes[STYXRPC_NAMED_CARRIER_MAX];
    size_t size;
    status = fvm_styxrpc_bytes(context, &packet, bytes, sizeof(bytes), &size);
    if (status != FVM_OK || !styxrpc_named_carrier_value(bytes, size))
    {
        return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
    }
    return fvm_named_decode(context, route(static_cast<FVM_StyxRpcMovies *>(state)), bytes, size, out);
}
}


/* [GC:] EN/RU: See session_methods.h. / См. session_methods.h. */
extern "C" FVM_Result fvm_styxrpc_module_ref_carrier(FVM_Context *context, FVM_Object *, unsigned argc,
    const FVM_Value *args, FVM_Value *out, void *state)
{
    FVM_StyxRpcMovies *movies = static_cast<FVM_StyxRpcMovies *>(state);
    if (!movies || !movies->refs || !movies->binding->client || argc != 1 ||
        args[0].type != FVM_VALUE_OBJECT || !typed_carrier(context, args[0]))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Object *object;
    FVM_Result status = fvm_object_create(context, &object);
    if (status != FVM_OK)
    {
        return status;
    }
    FVM_ObjectRootScope root(context, object);
    object->resource_kind = FVM_RESOURCE_STYXRPC_REF_CHANNEL;
    object->resource_result = *args;
    object->resource_result_valid = true;
    status = fvm_object_define_method_rooted(context, object, "send", send, state, object);
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(context, object, "recv", recv, state, object);
    }
    if (status == FVM_OK)
    {
        fvm_value_undefined(out);
        out->type = FVM_VALUE_OBJECT;
        out->object = object;
    }
    return status;
}
