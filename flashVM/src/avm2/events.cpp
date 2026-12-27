/* Copyright (c) 2026 bhgv
 * [GC:] EN: Dispatch AS3 events along a retained display path with one owner-thread budget.
 * RU: Доставлять события AS3 по удерживаемому пути сцены с общим бюджетом потока владельца.
 */
#include "events.hpp"
#include "event_members.hpp"
#include "abc_ids.h"
#include "activation.hpp"
#include "host_bindings.hpp"
#include "input_event_fields.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "stage.hpp"
#include "../core/native_call_guard.hpp"
#include "../core/object_root_scope.hpp"
#include "../standard/stage_update.hpp"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* [GC:] EN: Return a checked listener query along the current parent path of receiver.
 * RU: Проверить наличие слушателей вдоль текущего пути от receiver к корню. */
FVM_Result listener_query(FVM_Object &receiver, const FVM_Value &type, bool ancestors,
                          FVM_ExecutionWorkScope &work, FVM_Value &out)
{
    FVM_Object *node = &receiver;
    FVM_Object &delegate = event_dispatch_target(receiver);
    for (unsigned int depth = 0; node && depth <= FVM_MOVIECLIP_ADVANCE_MAX_DEPTH; ++depth)
    {
        FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_Object *table = 0;
        result = event_table(*node, false, table);
        if (result != FVM_OK || has_listener(table, type))
        {
            fvm_value_boolean(&out, result == FVM_OK);
            return result;
        }
        if (!ancestors)
        {
            break;
        }
        if (node == &receiver && &delegate != node)
        {
            node = &delegate;
        }
        else
        {
            result = display_parent(*node, node);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    fvm_value_boolean(&out, 0);
    return FVM_OK;
}


} // namespace


/* [GC:] EN/RU: See events.hpp. / См. events.hpp. */
FVM_Object &event_dispatch_target(FVM_Object &receiver)
{
    FVM_Object *delegate = receiver.resource_kind == FVM_RESOURCE_AVM2_EVENT_DISPATCHER ?
        load_object(&receiver, EventDelegate) : 0;
    return delegate ? *delegate : receiver;
}


/* [GC:] EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result capture_event_path(FVM_Object &target, fvm_detail::vector<FVM_Value> &path, FVM_ExecutionWorkScope &work)
{
    FVM_Object *node = 0;
    FVM_Result result = display_parent(target, node);
    while (result == FVM_OK && node)
    {
        if (path.size() > FVM_MOVIECLIP_ADVANCE_MAX_DEPTH)
        {
            return FVM_INVALID_ARGUMENT;
        }
        result = work.step();
        if (result == FVM_OK)
        {
            path.push_back(object(node));
            result = display_parent(*node, node);
        }
    }
    return result;
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
bool event_path_listens(FVM_Object &target, const FVM_Value &name, const fvm_detail::vector<FVM_Value> &path,
                        size_t first_parent)
{
    FVM_Object *table = 0;
    if (event_table(target, false, table) == FVM_OK && has_listener(table, name))
    {
        return true;
    }
    for (size_t i = first_parent; i < path.size(); ++i)
    {
        if (event_table(*path[i].object, false, table) == FVM_OK && has_listener(table, name))
        {
            return true;
        }
    }
    return false;
}


/* [GC:] EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result deliver_event_path(FVM_Object &target, FVM_Object &event, const fvm_detail::vector<FVM_Value> &path,
                              FVM_ExecutionWorkScope &work, size_t available, unsigned int depth, size_t first_parent)
{
    event.indexed[EventTarget] = object(&event_dispatch_target(target));
    FVM_Result result = FVM_OK;
    for (size_t i = path.size(); result == FVM_OK && i > first_parent && !(event_flags(event) & FVM_AVM2_EVENT_STOPPED); --i)
    {
        result = event_phase(*path[i - 1].object, event, FVM_AVM2_EVENT_CAPTURE, work, available, depth);
    }
    if (result == FVM_OK && !(event_flags(event) & FVM_AVM2_EVENT_STOPPED))
    {
        result = event_phase(target, event, FVM_AVM2_EVENT_AT_TARGET, work, available, depth);
    }
    if (event_flags(event) & FVM_AVM2_EVENT_BUBBLES)
    {
        for (size_t i = first_parent; result == FVM_OK && i < path.size() && !(event_flags(event) & FVM_AVM2_EVENT_STOPPED); ++i)
        {
            result = event_phase(*path[i].object, event, FVM_AVM2_EVENT_BUBBLE, work, available, depth);
        }
    }
    event.indexed[EventCurrent] = object(0);
    return result;
}

namespace
{

/* [GC:] EN: Copy the rooted source's native payload without cancellation or a dispatch path.
 * RU: Скопировать нативные данные удерживаемого source без отмены и пути доставки. */
FVM_Result clone_event(FVM_Object &source, FVM_Object *&event)
{
    const unsigned int flags = event_flags(source) & (FVM_AVM2_EVENT_BUBBLES | FVM_AVM2_EVENT_CANCELABLE);
    const LoaderEvent id = static_cast<LoaderEvent>(load_slot(&source, EventId).number);
    const FVM_Result result = new_event(source.owner, load_slot(&source, EventName), id, flags, event);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(source.owner, event);
    for (Slots::const_iterator i = source.indexed.begin(); i != source.indexed.end(); ++i)
    {
        const bool stage_position = i->first == InputStageX || i->first == InputStageY ||
            i->first == InputTapStageX || i->first == InputTapStageY;
        if (!stage_position && (i->first == EventBytes || i->first == EventBytesTotal ||
            i->first == EventText || i->first >= EventClass))
        {
            event->indexed[i->first] = i->second;
        }
    }
    reset_payload_clone(*event);
    return FVM_OK;
}


/* EN: Update or query the current event's propagation and default-action state.
 * RU: Изменить или проверить состояние распространения и действия по умолчанию. */
void control_event(FVM_Object &event, EventMethod method, FVM_Value &out)
{
    unsigned int flags = event_flags(event);
    if (method == CheckDefault)
    {
        fvm_value_boolean(&out, flags & FVM_AVM2_EVENT_CANCELLED);
        return;
    }
    if (method == PreventDefault)
    {
        if (flags & FVM_AVM2_EVENT_CANCELABLE)
        {
            flags |= FVM_AVM2_EVENT_CANCELLED;
        }
    }
    else
    {
        flags |= FVM_AVM2_EVENT_STOPPED;
        if (method == StopNow)
        {
            flags |= FVM_AVM2_EVENT_STOPPED_NOW;
        }
    }
    event.indexed[EventFlags] = number(flags);
}
}


/* [GC:] EN/RU: See events.hpp. / См. events.hpp. */
FVM_Result EventOperation::dispatch(FVM_Object &target, FVM_Object &source, FVM_Value &out)
{
    FVM_Context *context = target.owner;
    FVM_Object *event = &source;
    bool used = load_object(&source, EventTarget) != 0;
    if (source.resource_result_valid)
    {
        FVM_Value key, value;
        fvm_value_string(&key, "target");
        const FVM_Result read = frame_.access_late(object(&source), key, 0, value);
        if (read != FVM_OK)
        {
            return read;
        }
        const FVM_Result converted = coerce(context, value, BooleanType);
        if (converted != FVM_OK)
        {
            return converted;
        }
        used = value.boolean != 0;
    }
    if (used)
    {
        if (source.resource_result_valid)
        {
            FVM_Value name, cloned;
            fvm_value_string(&name, "clone");
            const FVM_Result result = frame_.call_late_property(object(&source), name, 0, 0, cloned);
            if (result != FVM_OK)
            {
                return result;
            }
            if (!loader_instance(context, EventType, cloned))
            {
                return raise_error(context, NativeTypeError, "Event.clone must return an Event",
                    FVM_AVM2_COERCION_ERROR);
            }
            event = cloned.object;
        }
        else
        {
            const FVM_Result result = clone_event(source, event);
            if (result != FVM_OK)
            {
                return result;
            }
        }
    }
    FVM_ObjectRootScope root(context, event);
    fvm_detail::vector<FVM_Value> path;
    FVM_ValueVectorRootScope roots(context, path);
    FVM_Result result = capture_event_path(event_dispatch_target(target), path, frame_.script_.work);
    if (result == FVM_OK)
    {
        result = deliver_event_path(target, *event, path, frame_.script_.work, frame_.available_, frame_.depth_ + 1);
    }
    if (result == FVM_OK)
    {
        fvm_value_boolean(&out, !(event_flags(*event) & FVM_AVM2_EVENT_CANCELLED));
    }
    return result;
}


/* EN/RU: See events.hpp. / См. events.hpp. */
FVM_Value event_property_key(const FVM_AVM2Movie &movie, const FVM_Value &receiver, const Property &binding)
{
    FVM_Value name = binding.member;
    if (name.type != FVM_VALUE_STRING && binding.dispatcher_member &&
        loader_instance(movie.owner, EventDispatcherInterfaceType, receiver))
    {
        const TraitKey &key = movie.member_names[binding.names];
        fvm_value_string_bytes(&name, key.text, key.length);
        if (!dispatcher_method_name(name))
        {
            fvm_value_undefined(&name);
        }
    }
    return name;
}


/* EN/RU: See events.hpp. / См. events.hpp. */
size_t event_arity(FVM_Context *context, const FVM_Value &receiver, const FVM_Value &name)
{
    const EventMethod method = native_event_method(event_native_receiver(context, receiver), name);
    return method == UnknownMethod ? FVM_AVM2_NO_METHOD : event_method_info(method).parameters;
}


/* EN/RU: See events.hpp. / См. events.hpp. */
bool dispatcher_method_name(const FVM_Value &name)
{
    return native_event_method(NativeEventDispatcher, name) < Stop;
}


/* [GC:] EN/RU: See events.hpp. / См. events.hpp. */
FVM_Result EventOperation::call(FVM_Object &receiver, const FVM_Value &name, size_t count,
                                const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = receiver.owner;
    const EventMethod method = native_event_method(event_native_receiver(context, object(&receiver)), name);
    if (method == UnknownMethod)
    {
        return FVM_NOT_FOUND;
    }
    const EventMethodInfo &signature = event_method_info(method);
    if (count < signature.minimum || (!signature.rest && count > signature.parameters))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of event arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_value_undefined(&out);
    if (method == Clone)
    {
        FVM_Object *copy = 0;
        const FVM_Result result = clone_event(receiver, copy);
        if (result == FVM_OK)
        {
            out = object(copy);
        }
        return result;
    }
    if (method == Format)
    {
        return receiver.resource_kind == FVM_RESOURCE_AVM2_LOAD_EVENT ? format(receiver, out) :
            format_dispatcher(receiver, out);
    }
    if (method == FormatFields)
    {
        return format_fields(receiver, count, args, out);
    }
    if (method == Redraw)
    {
        return fvm_builtin_update_after_event(context, &receiver, 0, 0, &out, 0);
    }
    if (method >= Stop)
    {
        control_event(receiver, method, out);
        return FVM_OK;
    }
    if (method == Dispatch)
    {
        if (receiver.resource_kind == FVM_RESOURCE_AVM2_LOADER_INFO)
        {
            return raise_error(context, NativeIllegalOperationError, "LoaderInfo cannot dispatch script events",
                               FVM_AVM2_LOADER_INFO_DISPATCH_ERROR);
        }
        if (!loader_instance(context, EventType, args[0]))
        {
            return FVM_INVALID_ARGUMENT;
        }
        return dispatch(receiver, *args[0].object, out);
    }
    fvm_detail::vector<FVM_Value> values(count);
    FVM_ValueVectorRootScope roots(context, values);
    for (size_t i = 0; i < count; ++i)
    {
        values[i] = args[i];
    }
    FVM_Result result = frame_.coerce_operand(values[0], StringType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    if (method == HasListener || method == WillTrigger)
    {
        return listener_query(receiver, values[0], method == WillTrigger, frame_.script_.work, out);
    }
    if (count > 3)
    {
        result = frame_.coerce_operand(values[3], IntType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_Object *table = 0;
    result = event_table(receiver, method == Listen, table);
    return result == FVM_OK && table ? loader_listeners(receiver, table, name, count, values.begin(), out) : result;
}
}
