/* Copyright (c) 2026 bhgv
 * [ASINC] [GC:] EN: Carry exact published references on a typed byte-array channel.
 * RU: Передавать точные опубликованные ссылки по типизированному каналу байтовых массивов.
 */
#include "session_module_refs.hpp"
#include "channel_local.h"
#include "../avm1/handlers/support.hpp"
#include "../capi/channel_options.h"
#include "../capi/variable_refs.hpp"
#include "../core/object_root_scope.hpp"
#include "styxrpc/named_channel.h"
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
    const FVM_NamedRoute result = {movies->binding, movies->binding->client, movies->refs};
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


/* [GC:] EN: Transfer one explicit module reference over the retained typed carrier.
 * A module owner controls the lease lifetime across the wait or buffered queue.
 * RU: Передать одну явную модульную ссылку по удерживаемому типизированному каналу.
 * Время жизни аренды при ожидании или буферизации определяет владелец модуля. */
FVM_Result send(FVM_Context *context, FVM_Object *self, unsigned argc, const FVM_Value *args,
    FVM_Value *out, void *state)
{
    if (!self || self->resource_kind != FVM_RESOURCE_STYXRPC_REF_CHANNEL ||
        fvm_channel_as_mode(argc, args, 1) < 0 || !fvm_is_variable_ref(args))
    {
        return FVM_INVALID_ARGUMENT;
    }
    unsigned char descriptor[1 + STYXRPC_MODULE_REF_WIRE_MAX];
    size_t size;
    const FVM_NamedRoute binding = route(static_cast<FVM_StyxRpcMovies *>(state));
    FVM_Result status = fvm_named_module_ref_encode(context, binding, args, descriptor + 1, sizeof(descriptor) - 1, &size);
    if (status != FVM_OK || !size)
    {
        return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
    }
    descriptor[0] = STYXRPC_NAMED_MODULE_REF;
    ++size;
    FVM_ExecutionRoots roots(context, size + 2);
    for (size_t i = 0; i < size; ++i)
    {
        fvm_value_number(&roots.values[i], descriptor[i]);
    }
    FVM_Value *packet = &roots.values[size];
    status = fvm_exec_literal_array(context, static_cast<unsigned>(size), roots.values.begin(), packet);
    if (status == FVM_OK)
    {
        if (argc == 2)
        {
            packet[1] = args[1];
        }
        status = fvm_object_call(context, self->resource_result.object, "send", argc, packet, out);
    }
    return status;
}


/* [GC:] EN: Convert one complete byte-array value into its original exact reference.
 * Return the carrier's undefined when the optional probe found no value.
 * RU: Восстановить точную ссылку из полного байтового массива.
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
    unsigned char bytes[1 + STYXRPC_MODULE_REF_WIRE_MAX];
    size_t size;
    status = fvm_styxrpc_bytes(context, &packet, bytes, sizeof(bytes), &size);
    if (status != FVM_OK || size < 2 || bytes[0] != STYXRPC_NAMED_MODULE_REF)
    {
        return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
    }
    return fvm_named_module_ref_decode(context, route(static_cast<FVM_StyxRpcMovies *>(state)), bytes + 1, size - 1, out);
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
