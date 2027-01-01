/* Copyright (c) 2026 bhgv
 * [GC:] EN: Manage listener tables shared by LoaderInfo and AS3 event dispatchers.
 * RU: Управлять таблицами слушателей LoaderInfo и диспетчеров событий AS3.
 */
#include "weak_listener.hpp"
#include "bound_method.hpp"
#include "abc_ids.h"
#include "events.hpp"
#include "frame_subscriptions.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "names.hpp"
#include "../core/object_root_scope.hpp"
#include <algorithm>
#include <new>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
enum Registration
{
    ListenerType,     /* Counted type string delivered to this registration. */
    ListenerFunction, /* Retained callback for a strong registration. */
    ListenerPriority, /* Signed dispatch priority. */
    ListenerOrder,    /* Registration order for equal priorities. */
    ListenerCapture,  /* True for a listener on the capture path. */
    ListenerWeakClosure /* The wrapper for a weak function or method. */
};
const fvm_detail::string EventTable("avm2_event_listeners"); /* Private registry key reused on every tick. */

enum ListenerArgument
{
    ListenerNameArgument,     /* Event name. */
    ListenerCallbackArgument, /* Bound Function. */
    ListenerCaptureArgument,  /* Optional capture flag. */
    ListenerPriorityArgument, /* Optional int priority. */
    ListenerWeakArgument,     /* Optional weak-reference flag. */
    ListenerArgumentCount     /* Maximum addEventListener argument count. */
};


/* EN: Compare callbacks in descending priority and then registration order.
 * RU: Упорядочить обработчики по убыванию приоритета, затем по порядку регистрации. */
bool dispatch_before(const FVM_Value &a, const FVM_Value &b)
{
    const double first = load_slot(a.object, ListenerPriority).number;
    const double second = load_slot(b.object, ListenerPriority).number;
    return first != second ? first > second :
        load_slot(a.object, ListenerOrder).number < load_slot(b.object, ListenerOrder).number;
}


/* EN: Match an exact counted registration, including embedded NULs.
 * RU: Сопоставить тип подписки по байтам и длине, включая встроенные нули. */
bool event_name_equal(const FVM_Value &a, const FVM_Value &b)
{
    return a.type == FVM_VALUE_STRING && b.type == FVM_VALUE_STRING &&
        fvm_value_string_size(&a) == fvm_value_string_size(&b) &&
        !std::memcmp(a.string, b.string, fvm_value_string_size(&a));
}


/* [GC:] EN: Construct and synchronously deliver a nonbubbling native event with optional data.
 * RU: Создать и синхронно доставить нативное невсплывающее событие с необязательными данными. */
FVM_Result native_event(FVM_Object &target, LoaderEvent id, size_t bytes, const char *text, FVM_ExecutionWorkScope &work,
                        size_t available = 0, unsigned int depth = 0, size_t total = 0)
{
    FVM_Object *info = 0;
    const FVM_Result found = event_table(target, false, info);
    FVM_Value name;
    fvm_value_string(&name, loader_event_name(id));
    if (found != FVM_OK || !has_listener(info, name))
    {
        return found;
    }
    FVM_Context *context = target.owner;
    FVM_Object *event = 0;
    FVM_Result result = new_event(context, name, id, 0, event);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, event);
    event->indexed[EventTarget] = object(&target);
    event->indexed[EventBytes] = number(static_cast<double>(bytes));
    if (id == LoadProgress)
    {
        event->indexed[EventBytesTotal] = number(static_cast<double>(total ? total : bytes));
    }
    if (text)
    {
        FVM_Value value;
        result = fvm_value_string(&value, text);
        result = fvm_native_result(context, result, &value);
        if (result != FVM_OK)
        {
            return result;
        }
        event->indexed[EventText] = value;
    }
    result = event_phase(target, *event, FVM_AVM2_EVENT_AT_TARGET, work, available, depth);
    event->indexed[EventCurrent] = object(0);
    return result;
}


/* EN: Inspect a rooted strong or weak registration without allocating.
 * RU: Проверить удерживаемую сильную либо слабую подписку без выделения памяти. */
bool listener_live(const FVM_Object *item)
{
    FVM_Object *weak = load_object(item, ListenerWeakClosure);
    return weak ? live_weak_listener(*weak) : load_object(item, ListenerFunction) != 0;
}


}


/* [GC:] EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result new_event(FVM_Context *context, const FVM_Value &name, LoaderEvent id, unsigned int flags, FVM_Object *&out)
{
    FVM_Result result = fvm_object_create(context, &out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, out);
    return initialize_event(*out, name, id, flags);
}


/* [GC:] EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result initialize_event(FVM_Object &event, const FVM_Value &name, LoaderEvent id, unsigned int flags)
{
    FVM_Value type = name;
    const FVM_Result result = fvm_native_result(event.owner, FVM_OK, &type);
    if (result != FVM_OK)
    {
        return result;
    }
    event.resource_kind = FVM_RESOURCE_AVM2_LOAD_EVENT;
    event.indexed[EventId] = number(id);
    event.indexed[EventName] = type;
    event.indexed[EventTarget] = object(0);
    event.indexed[EventCurrent] = object(0);
    event.indexed[EventPhase] = number(FVM_AVM2_EVENT_AT_TARGET);
    event.indexed[EventFlags] = number(flags);
    if (id == TimerTick || id == TimerComplete)
    {
        event.indexed[EventClass] = number(NativeTimerEvent);
    }
    else if (id == SocketSecurityError)
    {
        event.indexed[EventClass] = number(NativeSecurityErrorEvent);
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result event_table(FVM_Object &receiver, bool create, FVM_Object *&out)
{
    if (receiver.resource_kind == FVM_RESOURCE_AVM2_LOADER_INFO)
    {
        out = &receiver;
        return FVM_OK;
    }
    FVM_Object *holder = &receiver, *data = 0;
    if (state(&receiver, data) == FVM_OK)
    {
        holder = data;
    }
    out = 0;
    const Properties::const_iterator stored = holder->properties.find(EventTable);
    if (stored != holder->properties.end())
    {
        out = stored->second.object;
        return FVM_OK;
    }
    if (!create)
    {
        return FVM_OK;
    }
    FVM_Context *context = receiver.owner;
    FVM_Result result = fvm_object_create(context, &out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, out);
    FVM_Object *listeners = 0;
    result = fvm_object_create(context, &listeners);
    if (result == FVM_OK)
    {
        out->indexed[InfoListeners] = object(listeners);
        out->indexed[InfoSequence] = number(0);
        holder->properties[EventTable] = object(out);
    }
    return result;
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
bool has_listener(const FVM_Object *info, const FVM_Value &name, bool direct)
{
    if (!info)
    {
        return false;
    }
    const Slots &entries = load_object(info, InfoListeners)->indexed;
    for (Slots::const_iterator i = entries.begin(); i != entries.end(); ++i)
    {
        const FVM_Object *item = i->second.object;
        if ((!direct || !load_slot(item, ListenerCapture).boolean) &&
            event_name_equal(load_slot(item, ListenerType), name) && listener_live(item))
        {
            return true;
        }
    }
    return false;
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result loader_listeners(FVM_Object &receiver, FVM_Object *info, const FVM_Value &name, size_t count,
                             const FVM_Value *args, FVM_Value &out)
{
    const bool add = load_name(name, "addEventListener");
    const bool remove = load_name(name, "removeEventListener");
    const bool query = load_name(name, "hasEventListener");
    if (!add && !remove && !query)
    {
        return FVM_NOT_FOUND;
    }
    if ((query && count != 1) || (!query && count < 2) ||
        (remove && count > ListenerPriorityArgument) || count > ListenerArgumentCount ||
        args[ListenerNameArgument].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Context *context = info->owner;
    const FVM_Value &type = args[ListenerNameArgument];
    Slots &entries = load_object(info, InfoListeners)->indexed;
    if (query)
    {
        fvm_value_boolean(&out, has_listener(info, type));
        return FVM_OK;
    }
    if (!loader_instance(context, FunctionType, args[ListenerCallbackArgument]))
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value capture = count > ListenerCaptureArgument ? args[ListenerCaptureArgument] : number(0);
    const FVM_Result capture_result = coerce(context, capture, BooleanType);
    if (capture_result != FVM_OK)
    {
        return capture_result;
    }
    FVM_Value weak = count > ListenerWeakArgument ? args[ListenerWeakArgument] : number(0);
    const FVM_Result weak_result = coerce(context, weak, BooleanType);
    if (weak_result != FVM_OK)
    {
        return weak_result;
    }
    const LoaderEvent id = loader_event_id(type, false);
    FVM_Object *callback = args[ListenerCallbackArgument].object;
    for (Slots::iterator i = entries.begin(); i != entries.end();)
    {
        const unsigned long slot = i->first;
        FVM_Object *item = i->second.object;
        ++i;
        if (!listener_live(item))
        {
            entries.erase(slot);
        }
        else if (event_name_equal(load_slot(item, ListenerType), type) &&
            load_slot(item, ListenerCapture).boolean == capture.boolean &&
            (load_object(item, ListenerWeakClosure) ?
                same_weak_listener(*load_object(item, ListenerWeakClosure), *callback) :
                same_method(load_object(item, ListenerFunction), callback)))
        {
            if (remove)
            {
                entries.erase(slot);
                if (!capture.boolean && !has_listener(info, type, true))
                {
                    unregister_frame_subscription(*info, id);
                }
            }
            return FVM_OK;
        }
    }
    if (remove)
    {
        return FVM_OK;
    }
    const double sequence = load_slot(info, InfoSequence).number;
    if (entries.size() >= FVM_AVM2_LOADER_LISTENER_LIMIT || sequence >= FVM_AVM2_LISTENER_SEQUENCE_MAX)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_Value priority = count > ListenerPriorityArgument ? args[ListenerPriorityArgument] : number(0);
    FVM_Result result = coerce(context, priority, IntType);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_Object *item = 0;
    result = fvm_object_create(context, &item);
    if (result == FVM_OK)
    {
        FVM_ObjectRootScope root(context, item);
        FVM_Value owned = type;
        result = fvm_native_result(context, FVM_OK, &owned);
        if (result != FVM_OK)
        {
            return result;
        }
        item->indexed[ListenerType] = owned;
        if (weak.boolean)
        {
            FVM_Value closure;
            result = make_weak_listener(*callback, closure);
            if (result != FVM_OK)
            {
                return result;
            }
            item->indexed[ListenerWeakClosure] = closure;
        }
        else
        {
            item->indexed[ListenerFunction] = object(callback);
        }
        item->indexed[ListenerPriority] = priority;
        item->indexed[ListenerOrder] = number(sequence + 1);
        item->indexed[ListenerCapture] = capture;
        const unsigned long slot = static_cast<unsigned long>(sequence + 1);
        entries[slot] = object(item);
        if (!capture.boolean)
        {
            result = register_frame_subscription(receiver, *info, id);
            if (result != FVM_OK)
            {
                entries.erase(slot);
                return result;
            }
        }
        info->indexed[InfoSequence] = number(sequence + 1);
    }
    return result;
}


namespace
{


/* [GC:] EN: Resolve one retained registration at the snapshot boundary.
 * RU: Разрешить удерживаемую регистрацию при подготовке списка слушателей. */
FVM_Result phase_callback(FVM_Object &item, FVM_ExecutionWorkScope &work, FVM_Value &callback)
{
    callback = load_slot(&item, ListenerFunction);
    FVM_Object *weak = load_object(&item, ListenerWeakClosure);
    return weak ? weak_listener_function(*weak, work, callback) : FVM_OK;
}


/* [GC:] EN: Invoke a rooted callback and charge its dispatch. The caller
 * supplies the inherited guest budget for an event raised from another method.
 * RU: Вызвать удерживаемый обработчик и учесть доставку. Если событие возникло
 * внутри метода, использовать переданный бюджет этого вызова. */
FVM_Result invoke_phase_callback(FVM_Context *context, FVM_Object *callback, const FVM_Value &argument,
                                 FVM_ExecutionWorkScope &work, size_t available, unsigned int depth)
{
    const FVM_Result charged = work.step();
    if (charged != FVM_OK)
    {
        return charged;
    }
    FVM_Value ignored;
    return depth ? invoke_function(context, callback, object(0), 1, &argument, available, depth, work, ignored) :
        deliver_method(callback, argument, work);
}

}


/* [GC:] EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result event_phase(FVM_Object &target, FVM_Object &event, unsigned int phase, FVM_ExecutionWorkScope &work,
                       size_t available, unsigned int depth)
{
    FVM_Object *info = 0;
    FVM_Result result = event_table(target, false, info);
    if (result != FVM_OK || !info)
    {
        return result;
    }
    FVM_Context *context = target.owner;
    const bool capture = phase == FVM_AVM2_EVENT_CAPTURE;
    const FVM_Value name = load_slot(&event, EventName);
    FVM_Object *first = 0;
    fvm_detail::vector<FVM_Value> listeners;
    const Slots &entries = load_object(info, InfoListeners)->indexed;
    for (Slots::const_iterator i = entries.begin(); i != entries.end(); ++i)
    {
        FVM_Object *item = i->second.object;
        if (load_slot(item, ListenerCapture).boolean == capture && event_name_equal(load_slot(item, ListenerType), name))
        {
            if (!first)
            {
                first = item;
            }
            else
            {
                if (listeners.empty())
                {
                    listeners.push_back(object(first));
                }
                listeners.push_back(i->second);
            }
        }
    }
    if (!first)
    {
        return FVM_OK;
    }
    if (listeners.empty())
    {
        FVM_ObjectRootScope registration(context, first);
        FVM_Value callback;
        result = phase_callback(*first, work, callback);
        if (result != FVM_OK)
        {
            return result;
        }
        FVM_ObjectRootScope root(context, callback.type == FVM_VALUE_OBJECT ? callback.object : 0);
        event.indexed[EventCurrent] = object(&event_dispatch_target(target));
        event.indexed[EventPhase] = number(phase);
        return callback.type == FVM_VALUE_OBJECT && callback.object ?
            invoke_phase_callback(context, callback.object, object(&event), work, available, depth) : FVM_OK;
    }
    FVM_ValueVectorRootScope retained(context, listeners);
    std::sort(listeners.begin(), listeners.end(), dispatch_before);
    fvm_detail::vector<FVM_Value> callbacks;
    FVM_ValueVectorRootScope rooted_callbacks(context, callbacks);
    for (size_t i = 0; i < listeners.size(); ++i)
    {
        FVM_Value callback;
        result = phase_callback(*listeners[i].object, work, callback);
        if (result != FVM_OK)
        {
            return result;
        }
        if (callback.type == FVM_VALUE_OBJECT && callback.object)
        {
            callbacks.push_back(callback);
        }
    }
    event.indexed[EventCurrent] = object(&event_dispatch_target(target));
    event.indexed[EventPhase] = number(phase);
    const FVM_Value argument = object(&event);
    for (size_t i = 0; i < callbacks.size(); ++i)
    {
        result = invoke_phase_callback(context, callbacks[i].object, argument, work, available, depth);
        if (result != FVM_OK || (event_flags(event) & FVM_AVM2_EVENT_STOPPED_NOW))
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result loader_dispatch(FVM_Object *info, LoaderEvent id, size_t bytes, const char *text,
                           FVM_ExecutionWorkScope &work, size_t available, unsigned int depth)
{
    return native_event(*info, id, bytes, text, work, available, depth);
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result loader_progress(FVM_Object &info, size_t loaded, size_t total, FVM_ExecutionWorkScope &work)
{
    return native_event(info, LoadProgress, loaded, 0, work, 0, 0, total);
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result dispatch_native_event(FVM_Object &target, LoaderEvent id, FVM_ExecutionWorkScope &work)
{
    return native_event(target, id, 0, 0, work);
}
}
