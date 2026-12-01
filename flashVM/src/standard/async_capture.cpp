/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish exact binding changes at VM boundaries without sharing heap pointers.
 * RU: Публиковать точные изменения привязок на границах VM без общей кучи.
 */
#include "async_capture.hpp"
#include "async_tasks.hpp"
#include "../core/runtime.hpp"
#include "../avm1/handlers/support.hpp"
#include "../../ports/channel_sync.h"
#include "flashvm/gc.h"
#include "flashvm/property.h"
#include "flashvm/serialization.h"
#include <cstring>
#include <new>

#define FVM_ASYNC_CAPTURE_SLOTS 16U /* Bounded number of captured variables in one source unit. */
#define FVM_ASYNC_CAPTURE_BYTES 65536U /* Maximum detached representation of one captured value. */


namespace
{
typedef fvm_detail::vector<unsigned char> Bytes; /* Pointer-free serialized managed value. */
typedef fvm_detail::map<fvm_detail::string, FVM_Value> Properties; /* Owner-local exact data slots. */

/* EN: A detached representation plus alias links to other captured roots.
 * RU: Отделённое представление и связи с другими корнями захватов. */
struct CaptureValue
{
    Bytes wire;       /* Managed graph without VM pointers. */
    unsigned aliases; /* Same-object captured roots, including the root itself. */

    CaptureValue() : aliases(0) {}

    void swap(CaptureValue &other)
    {
        wire.swap(other.wire);
        unsigned previous = aliases;
        aliases = other.aliases;
        other.aliases = previous;
    }
};


struct CaptureSlot
{
    fvm_detail::string name; /* ASCII lexical name shared read-only between participants. */
    FVM_Object *owner; /* Pinned on the launching context; never dereferenced on a worker. */
    CaptureValue published; /* Last accepted representation under lock. */
    CaptureValue seen;      /* Last accepted worker baseline under lock. */
    CaptureValue offered;   /* Latest unconsumed worker write under lock. */
    bool pending;    /* An offer ready for the next owner receive boundary. */
    bool accepted;   /* The outstanding offer became the worker's baseline. */
    unsigned long version; /* Owner's publication counter. */

    CaptureSlot() : owner(0), pending(false), accepted(false), version(0) {}
};


/* EN: Limit the lock to serializers and plain data slots; callbacks run after release.
 * RU: Держать замок при сериализации и доступе к слотам, вызывать код после снятия. */
class Lock
{
    FVM_PortSync *sync_; /* Borrowed through the exchange. */
    Lock(const Lock &);
    Lock &operator=(const Lock &);

  public:
    explicit Lock(FVM_PortSync *sync) : sync_(sync) { fvm_port_sync_lock(sync_); }
    ~Lock() { fvm_port_sync_unlock(sync_); }
};


/* EN: Compare exact accepted bytes including type and counted string contents.
 * RU: Сравнить точные принятые байты с типом и содержимым строки. */
bool same(const Bytes &left, const Bytes &right)
{
    return left.size() == right.size() &&
        (left.empty() || !std::memcmp(left.begin(), right.begin(), left.size()));
}


/* EN: Compare the representation and captured root identity relations.
 * RU: Сравнить представление и отношения между корнями захватов. */
bool equal(const CaptureValue &left, const CaptureValue &right)
{
    return left.aliases == right.aliases && same(left.wire, right.wire);
}


/* EN: Read root aliases in the context that owns every supplied binding.
 * RU: Найти связи между корнями в контексте-владельце переданных привязок. */
unsigned aliases(FVM_Value *const *cells, unsigned count, unsigned index)
{
    if (cells[index]->type != FVM_VALUE_OBJECT)
    {
        return 0;
    }
    unsigned mask = 0;
    for (unsigned i = 0; i < count; ++i)
    {
        if (cells[i]->type == FVM_VALUE_OBJECT && cells[i]->object == cells[index]->object)
        {
            mask |= 1U << i;
        }
    }
    return mask;
}


/* [GC:] EN: Encode only values whose ownership can pass by detached serialization.
 * RU: Закодировать только значения, допускающие передачу отделённым снимком. */
FVM_Result encode(FVM_Context *context, const FVM_Value &value, Bytes &out)
{
    unsigned char *bytes = 0;
    size_t size = 0;
    FVM_Result status = fvm_value_serialize(context, &value, &bytes, &size);
    if (status != FVM_OK)
    {
        return status;
    }
    try
    {
        if (size <= FVM_ASYNC_CAPTURE_BYTES)
        {
            out.assign(bytes, bytes + size);
        }
        else
        {
            status = FVM_UNSUPPORTED;
        }
    }
    catch (...)
    {
        fvm_serialized_free(bytes);
        throw;
    }
    fvm_serialized_free(bytes);
    return status;
}


/* EN: Borrow one plain writable cell without evaluating a getter or setter.
 * RU: Заимствовать обычную доступную на запись ячейку без вызова аксессоров. */
FVM_Value *cell(FVM_Object *owner, const fvm_detail::string &name)
{
    Properties::iterator found = owner->properties.find(name);
    fvm_detail::map<fvm_detail::string, unsigned int>::const_iterator flags = owner->attributes.find(name);
    return found != owner->properties.end() && owner->accessors.find(name) == owner->accessors.end() &&
        (flags == owner->attributes.end() || !(flags->second & FVM_PROPERTY_READ_ONLY)) ? &found->second : 0;
}


}


/* EN: Find the binding in the definition scope, independently of the eventual caller.
 * RU: Найти ячейку в окружении определения независимо от будущего вызова. */
FVM_Object *fvm_async_binding_owner(FVM_Context *context, FVM_Object *scope, FVM_Object *target,
                                    const fvm_detail::string &name)
{
    for (unsigned depth = 0; scope && depth < 256; ++depth, scope = scope->prototype)
    {
        if (scope->properties.find(name) != scope->properties.end() ||
            scope->accessors.find(name) != scope->accessors.end())
        {
            return cell(scope, name) ? scope : 0;
        }
    }
    if (target && cell(target, name))
    {
        return target;
    }
    return cell(context->global, name) ? context->global : 0;
}


/* [GC:] EN: The native lock guards bytes and conflict state, never cross-heap reads.
 * RU: Нативный замок охраняет буферы и конфликт, без чтения чужой кучи. */
struct FVM_AsyncCapture
{
    FVM_PortSync *sync; /* Outlives both VM participants. */
    unsigned count;    /* Valid prefix, sealed before the task starts. */
    bool cancelled;    /* Stop was requested by the owning task. */
    bool conflict;     /* A simultaneous divergent replacement failed admission. */
    unsigned long wake_version; /* Last owner notification, under sync. */
    void (*notify)(void *); /* Optional host wake on a new worker offer. */
    void *notify_state;     /* Borrowed host state through join. */
    unsigned long wait_version; /* Last notification consumed by Async.wait, under sync. */
    CaptureSlot slots[FVM_ASYNC_CAPTURE_SLOTS]; /* Exact binding rows in source order. */

    FVM_AsyncCapture() : sync(0), count(0), cancelled(false), conflict(false), wake_version(0), notify(0), notify_state(0), wait_version(0) {}
};


/* EN/RU: See async_capture.hpp. / См. async_capture.hpp. */
void fvm_async_capture_cancel(FVM_AsyncCapture *capture)
{
    if (capture)
    {
        Lock lock(capture->sync);
        capture->cancelled = true;
        fvm_port_sync_signal_all(capture->sync);
    }
}


/* EN/RU: See async_capture.hpp. / См. async_capture.hpp. */
void fvm_async_capture_notify(FVM_AsyncCapture *capture, void (*notify)(void *), void *state)
{
    capture->notify = notify;
    capture->notify_state = state;
}


/* [GC:] EN/RU: See async_capture.hpp. / См. async_capture.hpp. */
void fvm_async_capture_destroy(FVM_Context *context, FVM_AsyncCapture *capture)
{
    if (!capture)
    {
        return;
    }
    for (unsigned i = 0; i < capture->count; ++i)
    {
        fvm_gc_unpin(context, capture->slots[i].owner);
    }
    if (capture->sync)
    {
        fvm_port_sync_destroy(capture->sync);
    }
    delete capture;
}


/* [GC:] EN/RU: See async_capture.hpp. / См. async_capture.hpp. */
FVM_Result fvm_async_capture_create(FVM_Context *context, FVM_Object *scope, FVM_Object *target,
                                    const FVM_Value &names, FVM_AsyncCapture **out, FVM_Value *initial)
{
    fvm_value_undefined(initial);
    *out = 0;
    if (names.type != FVM_VALUE_STRING || fvm_value_string_size(&names) == 0)
    {
        return names.type == FVM_VALUE_UNDEFINED || names.type == FVM_VALUE_STRING ? FVM_OK : FVM_INVALID_ARGUMENT;
    }
    FVM_AsyncCapture *capture = new (std::nothrow) FVM_AsyncCapture();
    if (!capture)
    {
        return FVM_OUT_OF_MEMORY;
    }
    FVM_Result status = FVM_OUT_OF_MEMORY;
    try
    {
        FVM_ExecutionRoots roots(context, 1);
        FVM_Value &copy = roots.values[0];
        copy.type = FVM_VALUE_OBJECT;
        capture->sync = fvm_port_sync_create();
        if (capture->sync && fvm_object_create(context, &copy.object) == FVM_OK)
        {
            status = FVM_OK;
            const size_t length = fvm_value_string_size(&names);
            FVM_Value *bindings[FVM_ASYNC_CAPTURE_SLOTS] = {0};
            for (size_t first = 0; status == FVM_OK && first < length;)
            {
                size_t end = first;
                while (end < length && names.string[end] != ' ')
                {
                    ++end;
                }
                if (end == first || end - first > 253 || capture->count == FVM_ASYNC_CAPTURE_SLOTS)
                {
                    status = FVM_INVALID_ARGUMENT;
                    break;
                }
                CaptureSlot &slot = capture->slots[capture->count];
                slot.name = fvm_detail::string(names.string + first, end - first);
                FVM_Object *owner = fvm_async_binding_owner(context, scope, target, slot.name);
                if (!owner)
                {
                    status = FVM_NOT_FOUND;
                    break;
                }
                status = fvm_gc_pin(context, owner);
                if (status != FVM_OK)
                {
                    break;
                }
                slot.owner = owner;
                bindings[capture->count++] = cell(owner, slot.name);
                copy.object->properties[slot.name] = *bindings[capture->count - 1];
                first = end + 1;
            }
            for (unsigned i = 0; status == FVM_OK && i < capture->count; ++i)
            {
                CaptureSlot &slot = capture->slots[i];
                status = encode(context, *bindings[i], slot.published.wire);
                slot.published.aliases = aliases(bindings, capture->count, i);
                slot.seen = slot.published;
            }
        }
        if (status == FVM_OK)
        {
            *initial = copy;
        }
    }
    catch (const std::bad_alloc &)
    {
        status = FVM_OUT_OF_MEMORY;
    }
    if (status == FVM_OK)
    {
        *out = capture;
    }
    else
    {
        fvm_async_capture_destroy(context, capture);
    }
    return status;
}


#include "async_capture_exchange.inc"


/* EN/RU: See async_capture.hpp. / См. async_capture.hpp. */
bool fvm_async_capture_ready(FVM_AsyncCapture *capture)
{
    if (!capture)
    {
        return false;
    }
    Lock lock(capture->sync);
    if (capture->conflict)
    {
        return true;
    }
    for (unsigned i = 0; i < capture->count; ++i)
    {
        if (capture->slots[i].pending)
        {
            return true;
        }
    }
    return false;
}


/* EN/RU: See async_capture.hpp. / См. async_capture.hpp. */
FVM_Result fvm_async_capture_owner(FVM_Context *context, FVM_AsyncCapture *capture, bool receive, unsigned long writer)
{
    if (receive && !fvm_async_capture_ready(capture))
    {
        return FVM_OK;
    }
    return exchange(context, capture, 0, receive, writer);
}


/* [GC:] EN/RU: See async_capture.hpp. / См. async_capture.hpp. */
FVM_Result fvm_async_capture_enter(FVM_Context *context, FVM_Object *function, FVM_AsyncCapture *capture)
{
    if (!capture)
    {
        return FVM_OK;
    }
    FVM_Value scope;
    if (fvm_object_get(context, function->resource_result.object, "closure", &scope) != FVM_OK ||
        scope.type != FVM_VALUE_OBJECT)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = fvm_gc_pin(context, scope.object);
    if (status == FVM_OK)
    {
        context->async_capture = capture;
        context->async_capture_scope = scope.object;
    }
    return status;
}


/* [GC:] EN/RU: See async_capture.hpp. / См. async_capture.hpp. */
void fvm_async_capture_leave(FVM_Context *context)
{
    if (context->async_capture_scope)
    {
        fvm_gc_unpin(context, context->async_capture_scope);
        context->async_capture_scope = 0;
    }
    context->async_capture = 0;
}


/* EN/RU: See async_capture.hpp. / См. async_capture.hpp. */
FVM_Result fvm_async_capture_poll(FVM_Context *context)
{
    return exchange(context, context->async_capture, context->async_capture_scope, false, 0);
}


/* EN: Park only the capturing worker; publication or stop wakes it.
 * RU: Приостановить только поток с захватами до публикации или отмены. */
FVM_Result fvm_builtin_async_wait(FVM_Context *context, FVM_Object *, unsigned count,
                                const FVM_Value *, FVM_Value *out, void *)
{
    FVM_AsyncCapture *capture = context->async_capture;
    if (count || !capture || !context->worker)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Result status = fvm_async_capture_poll(context);
    if (status != FVM_OK)
    {
        return status;
    }
    {
        Lock lock(capture->sync);
        while (!capture->cancelled && capture->wait_version == capture->wake_version)
        {
            fvm_port_sync_wait(capture->sync);
        }
        if (capture->cancelled || capture->conflict)
        {
            return FVM_ERROR;
        }
        capture->wait_version = capture->wake_version;
    }
    fvm_value_undefined(out);
    return fvm_async_capture_poll(context);
}
