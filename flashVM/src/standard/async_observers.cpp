/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deliver accepted variable publications through the context's callback queue.
 * RU: Доставлять принятые публикации переменных через очередь колбэков контекста.
 */
#include "async_tasks.hpp"
#include "async_capture.hpp"
#include "../avm1/handlers/support.hpp"
#include "flashvm/gc.h"
#include "flashvm/async.h"
#include "flashvm/serialization.h"
#include <cstring>


/* EN: Owner-local subscription with two explicit GC pins.
 * RU: Подписка в куче владельца с двумя явными корнями GC. */
struct FVM_AsyncObserver
{
    FVM_AsyncObserver *next;  /* Next subscription in this context. */
    FVM_Object *owner;      /* Receiver of the lexical load or store. */
    FVM_Object *callback;   /* Notification delivered by this owner's scheduler. */
    fvm_detail::string name; /* Exact variable name. */
};


/* [GC:] EN: Release both pins and the record on unsubscribe or owner shutdown.
 * RU: Освободить оба корня и запись при отмене подписки или закрытии владельца. */
static void remove_observer(FVM_Context *context, FVM_AsyncObserver **link)
{
    FVM_AsyncObserver *observer = *link;
    *link = observer->next;
    fvm_gc_unpin(context, observer->owner);
    fvm_gc_unpin(context, observer->callback);
    delete observer;
}


/* [GC:] EN: Discard C-side subscription roots before the heap is destroyed.
 * RU: Убрать корни подписок со стороны C до уничтожения кучи. */
void fvm_async_observers_cleanup(FVM_Context *context)
{
    while (context->async_observers)
    {
        remove_observer(context, &context->async_observers);
    }
}


/* [GC:] EN: Register, replace or clear one callback for a lexical binding.
 * RU: Установить, заменить или снять колбэк одной лексической привязки. */
FVM_Result fvm_builtin_async_observe(FVM_Context *context, FVM_Object *, unsigned count,
                                     const FVM_Value *args, FVM_Value *out, void *)
{
    if (count != 2 || args[0].type != FVM_VALUE_STRING ||
        (args[1].type != FVM_VALUE_NULL && (args[1].type != FVM_VALUE_OBJECT ||
        !args[1].object || args[1].object->resource_kind != FVM_RESOURCE_SCRIPT_FUNCTION)))
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_detail::string key(args[0].string, fvm_value_string_size(args));
    FVM_Object *scope = context->lexical_scopes.empty() ? 0 : context->lexical_scopes.back();
    FVM_Object *owner = fvm_async_binding_owner(context, scope, context->avm1_base_clip, key);
    if (!owner)
    {
        return FVM_NOT_FOUND;
    }
    FVM_AsyncObserver **link = &context->async_observers;
    while (*link && ((*link)->owner != owner || (*link)->name != key))
    {
        link = &(*link)->next;
    }
    fvm_value_undefined(out);
    if (args[1].type == FVM_VALUE_NULL)
    {
        if (*link)
        {
            remove_observer(context, link);
        }
        return FVM_OK;
    }
    FVM_AsyncObserver *observer = new FVM_AsyncObserver();
    try
    {
        observer->name.swap(key);
    }
    catch (...)
    {
        delete observer;
        throw;
    }
    FVM_Result status = fvm_gc_pin(context, owner);
    if (status == FVM_OK)
    {
        status = fvm_gc_pin(context, args[1].object);
        if (status != FVM_OK)
        {
            fvm_gc_unpin(context, owner);
        }
    }
    if (status != FVM_OK)
    {
        delete observer;
        return status;
    }
    if (*link)
    {
        remove_observer(context, link);
    }
    observer->owner = owner;
    observer->callback = args[1].object;
    observer->next = *link;
    *link = observer;
    return FVM_OK;
}


/* [GC:] EN: Copy a graph before publishing it to an independently scheduled callback.
 * RU: Скопировать граф до публикации отдельно планируемому колбэку. */
static FVM_Result snapshot(FVM_Context *context, const FVM_Value &value, FVM_Value *out)
{
    if (value.type != FVM_VALUE_OBJECT)
    {
        *out = value;
        return FVM_OK;
    }
    unsigned char *bytes = 0;
    size_t size = 0;
    FVM_Result status = fvm_value_serialize(context, &value, &bytes, &size);
    if (status == FVM_OK)
    {
        status = fvm_value_deserialize(context, bytes, size, out);
    }
    fvm_serialized_free(bytes);
    return status;
}


/* [GC:] EN: Schedule one event after the capture lock has been released.
 * RU: Поставить событие в очередь после снятия мьютекса захватов. */
FVM_Result fvm_async_observer_publish(FVM_Context *context, FVM_Object *owner, const char *name,
                                      const FVM_Value *values, unsigned long writer, unsigned long version)
{
    for (FVM_AsyncObserver *observer = context->async_observers; observer; observer = observer->next)
    {
        if (observer->owner == owner && !std::strcmp(observer->name.c_str(), name))
        {
            FVM_ExecutionRoots event(context, 5);
            FVM_Result result = snapshot(context, values[0], &event.values[0]);
            if (result == FVM_OK)
            {
                result = snapshot(context, values[1], &event.values[1]);
            }
            if (result == FVM_OK)
            {
                result = fvm_value_string(&event.values[2], name);
            }
            if (result == FVM_OK)
            {
                fvm_value_number(&event.values[3], static_cast<double>(writer));
                fvm_value_number(&event.values[4], static_cast<double>(version));
                unsigned long id;
                result = fvm_async_post(context, observer->callback, 5, event.values.begin(), &id);
                if (result == FVM_OK)
                {
                    context->async_event_pending = true;
                }
            }
            return result;
        }
    }
    return FVM_OK;
}
