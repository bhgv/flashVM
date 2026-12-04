/* Copyright (c) 2026 bhgv
 * EN: Marshal NetConnection.call and deliver RTMP replies to traced responders.
 * RU: Сериализовать NetConnection.call и передавать ответы RTMP управляемым получателям.
 */
#include "rtmp_session.hpp"
#include "rtmp_uri.h"
#include "../../core/object_root_scope.hpp"
#include "../../core/optional_method.hpp"
#include "../../core/string_internal.hpp"
#include <cstring>

namespace
{
const unsigned int max_arguments = 64U; /* Maximum script arguments in an AMF0 request. */
const size_t max_responders = 32U; /* Maximum outstanding calls on one application connection. */
const size_t native_count_bytes = 2U; /* Prefix used only by the internal AMF0 argument buffer. */


/* EN: Reserve protocol state transitions for the application transport.
 * RU: Зарезервировать команды состояния для транспорта приложения. */
bool application_method(const FVM_Value &name)
{
    const char *const reserved[] = {"connect", "close", "createStream", "deleteStream", "closeStream",
        "play", "publish", "releaseStream", "FCPublish", "FCUnpublish", "_result", "_error", "onStatus"};
    if (!fvm_rtmp_segment(name.string, fvm_value_string_size(&name)))
    {
        return false;
    }
    for (size_t i = 0; i < sizeof(reserved) / sizeof(*reserved); ++i)
    {
        if (!std::strcmp(name.string, reserved[i]))
        {
            return false;
        }
    }
    return true;
}
}

namespace fvm_net
{


/* EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
FVM_Result rtmp_call(FVM_Context *context, Connection &remote, unsigned int count, const FVM_Value *args)
{
    const unsigned long session = remote.rtmp_session;
    if (!session || !remote.rtmp_open || !count || count > max_arguments ||
        !rtmp_allowed(context, remote.storage->properties.find("uri")->second))
    {
        return FVM_OK;
    }
    const unsigned int supplied = count > 2 ? count - 2 : 0;
    fvm_detail::vector<FVM_Value> values(3U + supplied);
    FVM_Result result = fvm_exec_to_string(context, args, &values[0]);
    if (result != FVM_OK || session != remote.rtmp_session || !application_method(values[0]))
    {
        return result;
    }
    const bool respond = count > 1 && args[1].type == FVM_VALUE_OBJECT;
    if (respond && (remote.storage->indexed.size() >= max_responders || remote.rtmp_call == FVM_AVM1_RTMP_RPC_LAST))
    {
        return status(context, remote.object, "NetConnection.Call.Failed", true);
    }
    const unsigned long ticket = respond ? ++remote.rtmp_call : 0;
    fvm_value_number(&values[1], static_cast<double>(ticket));
    fvm_value_undefined(&values[2]);
    values[2].type = FVM_VALUE_NULL;
    for (unsigned int i = 0; i < supplied; ++i)
    {
        values[3U + i] = args[2U + i];
    }
    fvm_sol::Bytes body;
    result = fvm_sol::write_arguments(context, values.size(), values.begin(),
        FVM_AVM1_RTMP_MAX_COMMAND + native_count_bytes, body);
    if (result != FVM_OK || session != remote.rtmp_session)
    {
        return result == FVM_UNSUPPORTED ? FVM_OK : result;
    }
    if (respond)
    {
        remote.storage->indexed[ticket] = args[1];
    }
    result = rtmp_request(context, FVM_AVM1_RTMP_CALL, session, ticket, body.begin() + native_count_bytes,
        body.size() - native_count_bytes);
    if (result != FVM_OK)
    {
        remote.storage->indexed.erase(ticket);
        return result == FVM_OUT_OF_MEMORY ? result : status(context, remote.object, "NetConnection.Call.Failed", true);
    }
    return FVM_OK;
}


/* EN/RU: See rtmp_session.hpp. / См. rtmp_session.hpp. */
FVM_Result rtmp_reply(FVM_Context *context, Connection &remote, unsigned long ticket, unsigned int event,
    const void *bytes, size_t size)
{
    FVM_Object *target = remote.object;
    const char *method = event == FVM_AVM1_RTMP_SUBSCRIBED ? "onFCSubscribe" : "onFCUnsubscribe";
    if (ticket)
    {
        const fvm_detail::map<unsigned long, FVM_Value>::const_iterator pending = remote.storage->indexed.find(ticket);
        if (pending == remote.storage->indexed.end())
        {
            return FVM_NOT_FOUND;
        }
        target = pending->second.object;
        remote.storage->indexed.erase(ticket);
        method = event == FVM_AVM1_RTMP_CALL_RESULT ? "onResult" : "onStatus";
    }
    FVM_ObjectRootScope root(context, target);
    FVM_Value value;
    fvm_value_undefined(&value);
    size_t consumed = 0;
    const FVM_Result result = size ? fvm_sol::read_value(context, remote.storage, bytes, size, &value, &consumed) : FVM_OK;
    if (result == FVM_INVALID_ARGUMENT || result == FVM_UNSUPPORTED)
    {
        return FVM_OK;
    }
    return result == FVM_OK ? fvm_object_call_optional_args(context, target, method, 1, &value) : result;
}
}
