/* Copyright (c) 2026 bhgv
 * [GC:] EN: Reuse the native listener table and payload constructors for host services.
 * RU: Использовать общую таблицу подписок и конструкторы событий для служб хоста.
 */
#include "service_events.hpp"
#include "abc_ids.h"
#include "events.hpp"
#include "loader_state.hpp"
#include "payload_events.hpp"
#include "../core/execution_work_scope.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/connection/binary_socket.hpp"

namespace fvm_avm2
{


/* EN/RU: See service_events.hpp. / См. service_events.hpp. */
ServiceEventFrame::ServiceEventFrame(FVM_Context *context, size_t bytes, unsigned int next_depth)
    : context_(context), previous_(context->avm2_service_frame), available(bytes), depth(next_depth)
{
    context_->avm2_service_frame = this;
}


/* EN/RU: See service_events.hpp. / См. service_events.hpp. */
ServiceEventFrame::~ServiceEventFrame()
{
    context_->avm2_service_frame = previous_;
}


/* [GC:] EN/RU: See service_events.hpp. / См. service_events.hpp. */
FVM_Result service_event(FVM_Object &target, GlobalNative klass, const char *type,
                        const FVM_Value *first, const FVM_Value *second, FVM_Value *final_data,
                        const FVM_Value *third)
{
    FVM_ObjectRootScope target_root(target.owner, &target);
    FVM_Value args[6] = {};
    FVM_Result result = fvm_value_string(args, type);
    FVM_Object *listeners = 0;
    if (result == FVM_OK)
    {
        result = event_table(target, false, listeners);
    }
    if (result != FVM_OK || !has_listener(listeners, args[0]))
    {
        return result;
    }
    FVM_Object *event = 0;
    result = new_event(target.owner, args[0], LoadUnknown, 0, event);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope retained(target.owner, event);
    if (klass != NativeEvent)
    {
        if (first)
        {
            args[3] = *first;
        }
        if (second)
        {
            args[4] = *second;
        }
        if (third)
        {
            args[5] = *third;
        }
        result = init_payload_event(*event, klass, third ? 6 : second ? 5 : first ? 4 : 3, args);
    }
    if (result == FVM_OK)
    {
        using namespace fvm_movieclip_storage;
        event->indexed[EventTarget] = object(&event_dispatch_target(target));
        FVM_ExecutionWorkScope work(target.owner);
        const ServiceEventFrame *frame = target.owner->avm2_service_frame;
        result = event_phase(target, *event, FVM_AVM2_EVENT_AT_TARGET, work,
                             frame ? frame->available : 0, frame ? frame->depth : 0);
        event->indexed[EventCurrent] = object(0);
        if (result == FVM_OK && final_data)
        {
            FVM_Value key;
            fvm_value_string(&key, "data");
            result = read_payload_event(*event, key, *final_data);
        }
    }
    return result;
}


/* [GC:] EN/RU: See binary_socket.hpp. / См. binary_socket.hpp. */
FVM_Result xml_socket_event(FVM_Object &socket, FVM_BinarySocketEvent event, const unsigned char *data, size_t size)
{
    switch (event)
    {
    case FVM_BINARY_SOCKET_CONNECTED:
        return service_event(socket, NativeEvent, "connect");
    case FVM_BINARY_SOCKET_CLOSED:
        return service_event(socket, NativeEvent, "close");
    case FVM_BINARY_SOCKET_DATA:
    {
        FVM_Value text;
        const FVM_Result result = fvm_value_string_bytes(&text, reinterpret_cast<const char *>(data), size);
        return result == FVM_OK ? service_event(socket, NativeDataEvent, "data", &text) : result;
    }
    case FVM_BINARY_SOCKET_IO_ERROR:
    case FVM_BINARY_SOCKET_DENIED:
    {
        const bool denied = event == FVM_BINARY_SOCKET_DENIED;
        FVM_Value text;
        fvm_value_string(&text, denied ? "XMLSocket connection denied" : "XMLSocket connection failed");
        return service_event(socket, denied ? NativeSecurityErrorEvent : NativeIOErrorEvent,
                             denied ? "securityError" : "ioError", &text);
    }
    }
    return FVM_INVALID_ARGUMENT;
}
}
