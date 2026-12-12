/* Copyright (c) 2026 bhgv
 * [GC:] EN: Manage LoaderInfo listeners and deliver rooted event snapshots on the VM owner.
 * RU: Управлять слушателями LoaderInfo и доставлять удерживаемые снимки событий у владельца VM.
 */
#include "bound_method.hpp"
#include "loader.hpp"
#include "loader_state.hpp"
#include "../core/object_root_scope.hpp"
#include <algorithm>

namespace fvm_avm2
{
using namespace fvm_movieclip_storage;
namespace
{
enum Registration
{
    ListenerType,     /* LoaderEvent delivered to this registration. */
    ListenerFunction, /* Strong bound AVM2 callback. */
    ListenerPriority, /* Signed dispatch priority. */
    ListenerOrder     /* Registration order for equal priorities. */
};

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


/* [GC:] EN: Construct an event retaining its target and immutable payload.
 * RU: Создать событие с удерживаемой целью и неизменяемыми данными. */
FVM_Result make_event(FVM_Object *target, LoaderEvent id, size_t bytes, const char *text, FVM_Object **out)
{
    FVM_Context *context = target->owner;
    FVM_Object *event = 0;
    FVM_Result result = fvm_object_create(context, &event);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, event);
    event->resource_kind = FVM_RESOURCE_AVM2_LOAD_EVENT;
    event->indexed[EventId] = number(id);
    event->indexed[EventTarget] = object(target);
    event->indexed[EventBytes] = number(static_cast<double>(bytes));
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
    *out = event;
    return FVM_OK;
}


/* EN: Check an optional Boolean flag using the ordinary AVM2 coercion.
 * RU: Проверить необязательный булев флаг обычным преобразованием AVM2. */
FVM_Result require_false(FVM_Context *context, const FVM_Value &value)
{
    FVM_Value flag = value;
    const FVM_Result result = coerce(context, flag, BooleanType);
    if (result != FVM_OK)
    {
        return result;
    }
    return flag.boolean ? FVM_UNSUPPORTED : FVM_OK;
}
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result loader_listeners(FVM_Object *info, const FVM_Value &name, size_t count,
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
    const LoaderEvent id = loader_event_id(args[ListenerNameArgument], false);
    Slots &entries = load_object(info, InfoListeners)->indexed;
    if (query)
    {
        for (Slots::const_iterator i = entries.begin(); id != LoadUnknown && i != entries.end(); ++i)
        {
            if (load_slot(i->second.object, ListenerType).number == id)
            {
                fvm_value_boolean(&out, 1);
                return FVM_OK;
            }
        }
        fvm_value_boolean(&out, 0);
        return FVM_OK;
    }
    if (id == LoadUnknown || !loader_instance(context, FunctionType, args[ListenerCallbackArgument]))
    {
        return FVM_UNSUPPORTED;
    }
    if (count > ListenerCaptureArgument)
    {
        const FVM_Result result = require_false(context, args[ListenerCaptureArgument]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    if (count > ListenerWeakArgument)
    {
        const FVM_Result result = require_false(context, args[ListenerWeakArgument]);
        if (result != FVM_OK)
        {
            return result;
        }
    }
    FVM_Object *callback = args[ListenerCallbackArgument].object;
    for (Slots::iterator i = entries.begin(); i != entries.end(); ++i)
    {
        FVM_Object *item = i->second.object;
        if (load_slot(item, ListenerType).number == id && same_method(load_object(item, ListenerFunction), callback))
        {
            if (remove)
            {
                entries.erase(i->first);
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
        item->indexed[ListenerType] = number(id);
        item->indexed[ListenerFunction] = object(callback);
        item->indexed[ListenerPriority] = priority;
        item->indexed[ListenerOrder] = number(sequence + 1);
        entries[static_cast<unsigned long>(sequence + 1)] = object(item);
        info->indexed[InfoSequence] = number(sequence + 1);
    }
    return result;
}


/* [GC:] EN: Snapshot and dispatch the matching callbacks at the supplied target.
 * RU: Снять снимок подходящих обработчиков и вызвать их на заданной цели. */
static FVM_Result dispatch(FVM_Object *info, FVM_Object *target, LoaderEvent id, size_t bytes, const char *text,
                           FVM_ExecutionWorkScope &work)
{
    FVM_Context *context = info->owner;
    fvm_detail::vector<FVM_Value> listeners;
    FVM_ValueVectorRootScope retained(context, listeners);
    const Slots &entries = load_object(info, InfoListeners)->indexed;
    for (Slots::const_iterator i = entries.begin(); i != entries.end(); ++i)
    {
        if (load_slot(i->second.object, ListenerType).number == id)
        {
            listeners.push_back(i->second);
        }
    }
    if (listeners.empty())
    {
        return FVM_OK;
    }
    std::sort(listeners.begin(), listeners.end(), dispatch_before);
    FVM_Object *event = 0;
    FVM_Result result = make_event(target, id, bytes, text, &event);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope event_root(context, event);
    const FVM_Value argument = object(event);
    for (size_t i = 0; i < listeners.size(); ++i)
    {
        result = work.step();
        if (result == FVM_OK)
        {
            result = deliver_method(load_object(listeners[i].object, ListenerFunction), argument, work);
        }
        if (result != FVM_OK)
        {
            return result;
        }
    }
    return FVM_OK;
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result loader_dispatch(FVM_Object *info, LoaderEvent id, size_t bytes, const char *text,
                           FVM_ExecutionWorkScope &work)
{
    return dispatch(info, info, id, bytes, text, work);
}


/* EN/RU: See loader_state.hpp. / См. loader_state.hpp. */
FVM_Result dispatch_enter_frame(FVM_Object *listeners, FVM_Object *target, FVM_ExecutionWorkScope &work)
{
    return dispatch(listeners, target, EnterFrame, 0, 0, work);
}
}
