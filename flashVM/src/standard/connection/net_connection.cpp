/* Copyright (c) 2026 bhgv
 * EN: Implement a local AVM1 NetConnection and its owner status callbacks.
 * RU: Локальный NetConnection AVM1 и его уведомления у владельца.
 */
#include "net_stream.hpp"
#include "../movieclip_storage.hpp"
#include "../../core/optional_method.hpp"

namespace
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Construct a typed, initially closed NetConnection on the current prototype.
 * RU: Создать типизированный отключённый NetConnection на текущем прототипе. */
FVM_Result construct(FVM_Context *context, FVM_Object *self, unsigned count, const FVM_Value *args,
    FVM_Value *out, void *klass)
{
    const FVM_Result result = fvm_connections::construct(context, self, count, args, out, klass);
    if (result == FVM_OK)
    {
        FVM_Object *object = out->object;
        object->resource_kind = FVM_RESOURCE_NET_CONNECTION;
        fvm_value_boolean(&object->resource_result, 0);
        object->resource_result_valid = true;
    }
    return result;
}


/* [GC:] EN: Test that object is an owned NetConnection before reading native state.
 * RU: Проверить тип и владение объектом перед чтением его состояния. */
bool owned(FVM_Context *context, FVM_Object *object)
{
    return object && object->owner == context && object->resource_kind == FVM_RESOURCE_NET_CONNECTION &&
        object->resource_result_valid;
}


/* [GC:] EN: Close this local connection and invalidate streams using it.
 * RU: Закрыть локальное соединение и остановить связанные потоки. */
void disconnect(FVM_Context *context, FVM_Object *self)
{
    fvm_value_boolean(&self->resource_result, 0);
    for (FVM_NetStreamState *stream = context->net_streams; stream; stream = stream->next)
    {
        if (stream->connection == self)
        {
            fvm_net::close(*stream);
        }
    }
}


/* [GC:] EN: Activate a local connection for null. A remote URL reports failure without opening a socket.
 * RU: Открыть локальное соединение для null. Для удалённого URL сообщить отказ без открытия сокета. */
FVM_Result connect(FVM_Context *context, FVM_Object *self, unsigned count, const FVM_Value *args,
    FVM_Value *out, void *)
{
    if (!owned(context, self))
    {
        return FVM_OK;
    }
    const bool local = count && args[0].type == FVM_VALUE_NULL;
    if (!local)
    {
        disconnect(context, self);
    }
    fvm_value_boolean(&self->resource_result, local);
    fvm_value_boolean(out, local);
    return fvm_net::status(context, self, local ? "NetConnection.Connect.Success" :
        "NetConnection.Connect.Failed", !local);
}


/* [GC:] EN: Close a connected receiver and deliver its connection event.
 * RU: Закрыть активного получателя и передать его событие. */
FVM_Result close_connection(FVM_Context *context, FVM_Object *self, unsigned, const FVM_Value *, FVM_Value *, void *)
{
    if (!fvm_net::connected(context, self))
    {
        return FVM_OK;
    }
    disconnect(context, self);
    return fvm_net::status(context, self, "NetConnection.Connect.Closed", false);
}


/* [GC:] EN: Read the connection flag without consulting script properties.
 * RU: Прочитать состояние соединения без доступа к свойствам скрипта. */
FVM_Result get_connected(FVM_Context *context, FVM_Object *self, unsigned, const FVM_Value *, FVM_Value *out, void *)
{
    if (owned(context, self))
    {
        *out = self->resource_result;
    }
    return FVM_OK;
}


/* [GC:] EN: The local connection has no server URI.
 * RU: У локального соединения нет URI сервера. */
FVM_Result get_uri(FVM_Context *context, FVM_Object *self, unsigned, const FVM_Value *, FVM_Value *out, void *)
{
    if (owned(context, self))
    {
        out->type = FVM_VALUE_NULL;
    }
    return FVM_OK;
}
}

namespace fvm_net
{

/* EN: Stable local connection bindings. / RU: Стабильные привязки локального соединения. */
const fvm_connections::Binding connection_bindings[] = {
    {FVM_NET_CONNECTION_CALLBACK_ID, 0, construct},
    {FVM_NET_CONNECTION_CALLBACK_ID + 1, "connect", connect},
    {FVM_NET_CONNECTION_CALLBACK_ID + 2, "close", close_connection},
    {FVM_NET_CONNECTION_CALLBACK_ID + 3, "connected", get_connected},
    {FVM_NET_CONNECTION_CALLBACK_ID + 4, "uri", get_uri},
    {0, 0, 0}};


/* EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
bool connected(FVM_Context *context, FVM_Object *object)
{
    return owned(context, object) && object->resource_result.boolean != 0;
}


/* [GC:] EN/RU: See net_stream.hpp. / См. net_stream.hpp. */
FVM_Result status(FVM_Context *context, FVM_Object *target, const char *code, bool error)
{
    FVM_Object *event = 0;
    FVM_Result result = fvm_object_create(context, &event);
    FVM_Value name, level;
    if (result == FVM_OK)
    {
        result = fvm_value_string(&name, code);
    }
    if (result == FVM_OK)
    {
        result = fvm_value_string(&level, error ? "error" : "status");
    }
    if (result == FVM_OK)
    {
        event->prototype = context->object_builtin_prototype;
        /* [GC:] Object-set adopts constant string inputs into the current context. */
        result = fvm_object_set(context, event, "code", &name);
    }
    if (result == FVM_OK)
    {
        result = fvm_object_set(context, event, "level", &level);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    const FVM_Value input = object(event);
    return fvm_object_call_optional_args(context, target, "onStatus", 1, &input);
}
}
