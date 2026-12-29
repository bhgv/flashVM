/* Copyright (c) 2026 bhgv
 * [GC:] EN: Initialize native Event and EventDispatcher state on an existing receiver.
 * RU: Инициализировать нативные Event и EventDispatcher на готовом получателе.
 */
#include "events.hpp"
#include "air_permissions.hpp"
#include "game_input.hpp"
#include "audio_output.hpp"
#include "abc_ids.h"
#include "activation.hpp"
#include "host_bindings.hpp"
#include "input_events.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;


/* EN/RU: See events.hpp. / См. events.hpp. */
bool event_constructor(GlobalNative id)
{
    return id == NativeEvent || id == NativeEventDispatcher || id == NativeMouseEvent ||
        id == NativeKeyboardEvent || id == NativeFocusEvent || id == NativeTouchEvent ||
        id == NativeTimerEvent || gesture_event_class(id) || payload_event_class(id);
}


/* EN/RU: See events.hpp. / См. events.hpp. */
size_t event_constructor_arity(GlobalNative id)
{
    if (id == NativeEventDispatcher)
    {
        return 1;
    }
    return payload_event_class(id) ? payload_event_arity(id) : input_event_arity(id);
}


/* [GC:] EN/RU: See events.hpp. / См. events.hpp. */
FVM_Result EventOperation::construct(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    FVM_Object *receiver = 0;
    FVM_Result result = fvm_object_create(context, &receiver);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, receiver);
    result = initialize(*receiver, id, count, args);
    if (result == FVM_OK)
    {
        out = object(receiver);
    }
    return result;
}


/* [GC:] EN/RU: See events.hpp. / См. events.hpp. */
FVM_Result EventOperation::initialize(FVM_Object &receiver, GlobalNative id, size_t count, const FVM_Value *args)
{
    FVM_Context *context = receiver.owner;
    if (id == NativeEventDispatcher)
    {
        if (count > 1)
        {
            return raise_error(context, NativeArgumentError, "Wrong number of EventDispatcher arguments",
                               FVM_AVM2_ARGUMENT_COUNT_ERROR);
        }
        const FVM_Value delegate = count ? args[0] : object(0);
        if (delegate.type != FVM_VALUE_NULL && delegate.type != FVM_VALUE_UNDEFINED &&
            !loader_instance(context, EventDispatcherInterfaceType, delegate))
        {
            return raise_error(context, NativeTypeError, "EventDispatcher target must implement IEventDispatcher",
                               FVM_AVM2_COERCION_ERROR);
        }
        receiver.resource_kind = FVM_RESOURCE_AVM2_EVENT_DISPATCHER;
        if (delegate.type == FVM_VALUE_OBJECT)
        {
            receiver.indexed[EventDelegate] = delegate;
        }
        return FVM_OK;
    }
    if (id == NativePermissionEvent && !air_permissions_admitted(context))
    {
        return raise_error(context, NativeReferenceError, "PermissionEvent requires AIR", FVM_AVM2_SEALED_READ_ERROR);
    }
    if (id == NativeAudioOutputChangeEvent && !audio_output_admitted(context))
    {
        return raise_error(context, NativeReferenceError, "AudioOutputChangeEvent requires FP27", FVM_AVM2_SEALED_READ_ERROR);
    }
    if (id == NativeGameInputEvent && !game_input_admitted(context))
    {
        return raise_error(context, NativeReferenceError, "GameInputEvent requires FP11.8", FVM_AVM2_SEALED_READ_ERROR);
    }
    const bool payload = payload_event_class(id);
    const size_t maximum = event_constructor_arity(id);
    if (!count || count > maximum)
    {
        return raise_error(context, NativeArgumentError, "Event requires a type", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_detail::vector<FVM_Value> values(1);
    FVM_ValueVectorRootScope roots(context, values);
    values[0] = args[0];
    FVM_Result result = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    unsigned int flags = (id == NativeMouseEvent || id == NativeKeyboardEvent || id == NativeFocusEvent ||
        id == NativeTouchEvent || gesture_event_class(id)) && count < 2 ?
        FVM_AVM2_EVENT_BUBBLES : 0;
    for (size_t i = 1; i < count && i < 3; ++i)
    {
        FVM_Value flag = args[i];
        result = coerce(context, flag, BooleanType);
        if (result != FVM_OK)
        {
            return result;
        }
        if (flag.boolean)
        {
            flags |= i == 1 ? FVM_AVM2_EVENT_BUBBLES : FVM_AVM2_EVENT_CANCELABLE;
        }
    }
    result = initialize_event(receiver, values[0], LoadUnknown, flags);
    if (result != FVM_OK)
    {
        return result;
    }
    if (id == NativeTimerEvent)
    {
        receiver.indexed[EventClass] = number(id);
    }
    return payload ? init_payload_event(receiver, id, count, args) : init_input_event(receiver, id, count, args);
}
}
