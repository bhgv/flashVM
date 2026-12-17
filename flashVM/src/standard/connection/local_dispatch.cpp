/* Copyright (c) 2026 bhgv
 * EN: Drain LocalConnection mailboxes and invoke authorized callbacks on their owners.
 * RU: Обслуживать очереди LocalConnection и вызывать разрешённые обработчики у владельцев.
 */
#include "local_connection.hpp"
#include "../../avm2/library_connections.hpp"
#include "../../avm2/library_services.hpp"
#include "../../avm2/service_events.hpp"
#include "../../core/optional_method.hpp"
#include "../../core/value_vector_root_scope.hpp"
#include "../xml/xml_internal.hpp"
#include "flashvm/exception.h"
#include <cstring>

namespace
{
using namespace fvm_local;


/* [GC:] EN: An uncaught asynchronous listener exception does not cancel later messages.
 * RU: Необработанное исключение асинхронного получателя не отменяет следующие сообщения. */
FVM_Result listener_result(FVM_Context *context, FVM_Result result)
{
    return result == FVM_EXCEPTION ? fvm_exception_clear(context) : result;
}


/* [GC:] EN: Resolve the receiving object's domain callback. Same-origin senders are admitted by default.
 * RU: Вызвать обработчик проверки домена. Отправитель того же происхождения допускается по умолчанию. */
FVM_Result authorize(FVM_Context *context, Binding *binding, const Message &message, bool &allowed)
{
    allowed = false;
    if (!binding)
    {
        return FVM_OK;
    }
    const bool insecure = binding->origin.secure && !message.source_secure;
    const bool legacy = binding->origin.version == FVM_SWF_VERSION_6 && message.source_version == FVM_SWF_VERSION_6;
    const char *sender_domain = domain_name(message.source_domain.c_str(), legacy);
    const char *receiver_domain = domain_name(binding->origin.domain.c_str(), legacy);
    const bool default_allow = !insecure && binding->origin.remote == message.source_remote &&
        !std::strcmp(receiver_domain, sender_domain);
    FVM_Object *object = binding->object;
    if (fvm_avm2::service_value_id(context, object) == fvm_avm2::NativeLocalConnection)
    {
        allowed = default_allow || fvm_avm2::local_domain_granted(*object, insecure, sender_domain);
        return FVM_OK;
    }
    FVM_Value method;
    FVM_Result result =
        fvm_object_get(context, object, insecure && !legacy ? "allowInsecureDomain" : "allowDomain", &method);
    if (result == FVM_NOT_FOUND || (result == FVM_OK &&
        (method.type != FVM_VALUE_OBJECT || !method.object->invocable.callback)))
    {
        allowed = default_allow;
        return FVM_OK;
    }
    if (result != FVM_OK)
    {
        return listener_result(context, result);
    }
    FVM_Value domain, answer;
    result = fvm_value_string(&domain, sender_domain);
    if (result == FVM_OK)
    {
        result = fvm_function_invoke(context, method.object, object, 1, &domain, &answer);
    }
    if (result == FVM_OK)
    {
        allowed = answer.type == FVM_VALUE_BOOLEAN && answer.boolean != 0;
    }
    return listener_result(context, result);
}


/* [GC:] EN: Decode the payload into the receiver heap and invoke its selected method.
 * RU: Декодировать аргументы в куче получателя и вызвать выбранный метод. */
FVM_Result invoke(FVM_Context *context, Binding *binding, const Message &message, bool &delivered)
{
    fvm_detail::vector<FVM_Value> values;
    FVM_ValueVectorRootScope retained(context, values);
    FVM_Object *object = binding->object;
    FVM_Result result = fvm_sol::read_arguments(context, binding->factories, message.bytes, values);
    if (message.route_id && (result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED))
    {
        delivered = false;
        return FVM_OK;
    }
    if (result == FVM_OK)
    {
        result = fvm_avm2::service_value_id(context, object) == fvm_avm2::NativeLocalConnection ?
            fvm_avm2::call_connection_client(*object, message.method.data(), message.method.size(),
                                             values.size(), values.begin()) :
            fvm_object_call_optional_bytes(context, object, message.method.data(), message.method.size(),
                                            static_cast<unsigned int>(values.size()), values.begin());
    }
    return listener_result(context, result);
}


/* [GC:] EN: Authorize, report sender status first on the same owner, and then invoke the target.
 * RU: Проверить доступ, сначала сообщить результат отправителю у того же владельца, затем вызвать цель. */
FVM_Result process_local(FVM_Context *context, FVM_LocalConnectionState *owner, Binding *binding,
    const Message &message)
{
    FVM_Object *object = binding ? binding->object : 0;
    bool allowed;
    FVM_Result result = authorize(context, binding, message, allowed);
    Binding *active = receiver(owner, message.destination);
    allowed = allowed && active && active->object == object;
    FVM_Object *sender = finish(context, owner, message.ticket);
    if (result == FVM_OK)
    {
        result = notify(context, sender, allowed);
    }
    if (result == FVM_OK && allowed)
    {
        active = receiver(owner, message.destination);
        if (active && active->object == object)
        {
            result = invoke(context, active, message, allowed);
        }
    }
    return result;
}
}

namespace fvm_local
{


/* [GC:] EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
FVM_Result deliver(FVM_Context *context, Binding *binding, const Message &message, bool &delivered)
{
    FVM_Object *object = binding ? binding->object : 0;
    FVM_Result result = authorize(context, binding, message, delivered);
    Binding *active = receiver(context->local_connections, message.destination);
    delivered = delivered && active && active->object == object &&
        (!message.route_id || active->route_id == message.route_id);
    if (result == FVM_OK && delivered)
    {
        result = invoke(context, active, message, delivered);
    }
    return result;
}


/* [GC:] EN/RU: See local_connection.hpp. / См. local_connection.hpp. */
FVM_Result notify(FVM_Context *context, FVM_Object *sender, bool delivered)
{
    if (!sender)
    {
        return FVM_OK;
    }
    if (fvm_avm2::service_value_id(context, sender) == fvm_avm2::NativeLocalConnection)
    {
        FVM_Value code, level;
        fvm_value_string(&code, "");
        fvm_value_string(&level, delivered ? "status" : "error");
        return listener_result(context, fvm_avm2::service_event(*sender, fvm_avm2::NativeStatusEvent,
                                                                "status", &code, &level));
    }
    FVM_Object *status = 0;
    FVM_Result result = fvm_object_create(context, &status);
    if (result == FVM_OK)
    {
        FVM_Value level;
        status->prototype = context->object_builtin_prototype;
        result = fvm_value_string(&level, delivered ? "status" : "error");
        if (result == FVM_OK)
        {
            result = fvm_object_set(context, status, "level", &level);
        }
    }
    if (result == FVM_OK)
    {
        FVM_Value value = fvm_xml::object(status);
        result = fvm_object_call_optional_args(context, sender, "onStatus", 1, &value);
    }
    return listener_result(context, result);
}
}

namespace fvm_connections
{


/* [GC:] EN/RU: See connections.hpp. / См. connections.hpp. */
FVM_Result poll_local_connection(FVM_Context *context, int &pending)
{
    FVM_LocalConnectionState *owner = context->local_connections;
    if (!owner)
    {
        return FVM_OK;
    }
    const unsigned int receipts = queued(owner->receipts);
    const unsigned int incoming = queued(owner->inbox);
    const unsigned int outgoing = owner->outgoing.count;
    FVM_Result result = context->local_connection_ipc ? ipc_poll(context, owner) : FVM_OK;
    for (unsigned int i = 0; i < receipts && result == FVM_OK; ++i)
    {
        Message *message = take(owner->receipts);
        FVM_Object *sender = finish(context, owner, message->ticket);
        result = notify(context, sender, message->delivered);
        delete message;
    }
    for (unsigned int i = 0; i < incoming && result == FVM_OK; ++i)
    {
        Message *message = take(owner->inbox);
        result = deliver(context, receiver(owner, message->destination), *message, message->delivered);
        complete(message);
    }
    for (unsigned int i = 0; i < outgoing && result == FVM_OK; ++i)
    {
        Message *message = owner->outgoing.pop();
        bool handed_off;
        fvm_local::Binding *binding = route(owner, message, handed_off);
        if (!handed_off && !fvm_local::ipc_post(owner, message))
        {
            result = process_local(context, owner, binding, *message);
            delete message;
        }
    }
    if (owner->bindings || owner->pending)
    {
        pending = 1;
    }
    return result;
}
}
