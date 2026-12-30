/* Copyright (c) 2026 bhgv
 * [GC:] EN: FP11.4/11.5 Worker and synchronization trait metadata and owner-local dispatch.
 * RU: Метаданные трейтов FP11.4 Worker и диспетчеризация в локальном контексте.
 */
#include "standard_message_channel.hpp"
#include "standard_sync.hpp"
#include "caller_api_level.hpp"
#include "builtin_names.hpp"
#include "core_members.hpp"
#include "host_bindings.hpp"
#include "abc_ids.h"
#include "vector_value.hpp"
#include "../core/object_root_scope.hpp"

namespace fvm_avm2
{

/* EN/RU: Recognize a native id without consulting a context.
 * RU: Распознать нативный ID без контекста. */
bool standard_worker_class(GlobalNative id)
{
    return id == NativeStandardWorker || id == NativeStandardWorkerDomain || id == NativeStandardWorkerState ||
        id == NativeStandardMessageChannel || id == NativeStandardMessageChannelState || standard_sync_class(id);
}


/* EN/RU: Return a borrowed constant qualified name, or null.
 * RU: Вернуть постоянное полное имя либо null. */
const char *standard_worker_class_name(GlobalNative id)
{
    switch (id)
    {
    case NativeStandardWorker: return "flash.system::Worker";
    case NativeStandardWorkerDomain: return "flash.system::WorkerDomain";
    case NativeStandardWorkerState: return "flash.system::WorkerState";
    case NativeStandardMessageChannel: return "flash.system::MessageChannel";
    case NativeStandardMessageChannelState: return "flash.system::MessageChannelState";
    case NativeStandardMutex: return "flash.concurrent::Mutex";
    case NativeStandardCondition: return "flash.concurrent::Condition";
    default: return 0;
    }
}


/* EN/RU: Return the exact instance type, or AnyType for constants.
 * RU: Вернуть точный тип либо AnyType для констант. */
Type standard_worker_type(GlobalNative id)
{
    return id == NativeStandardWorker ? StandardWorkerType :
        id == NativeStandardWorkerDomain ? StandardWorkerDomainType :
        id == NativeStandardMessageChannel ? StandardMessageChannelType :
        id == NativeStandardMutex ? StandardMutexType : id == NativeStandardCondition ? StandardConditionType : AnyType;
}


/* EN/RU: Resolve a counted local name within system/concurrent packages into out.
 * RU: Разрешить имя с длиной в пакетах system/concurrent в out. */
bool standard_worker_name(const FVM_Value &name, unsigned int packages, Name &out)
{
    GlobalNative id = NoNative;
    if (packages & ConcurrentPackage)
    {
        id = core_name(name, "Mutex") ? NativeStandardMutex :
            core_name(name, "Condition") ? NativeStandardCondition : NoNative;
    }
    if (id == NoNative && (packages & SystemPackage))
    {
        id = core_name(name, "Worker") ? NativeStandardWorker :
            core_name(name, "WorkerDomain") ? NativeStandardWorkerDomain :
            core_name(name, "WorkerState") ? NativeStandardWorkerState :
            core_name(name, "MessageChannel") ? NativeStandardMessageChannel :
            core_name(name, "MessageChannelState") ? NativeStandardMessageChannelState : NoNative;
    }
    if (id == NoNative)
    {
        return false;
    }
    out.native = id;
    out.type = standard_worker_type(id);
    out.builtin_type = out.type != AnyType;
    return true;
}


/* EN/RU: Check active caller for FP11.4 Worker or FP11.5 synchronization by ID.
 * RU: Проверить профиль вызывающего: FP11.4 Worker либо FP11.5 синхронизация по ID. */
bool standard_worker_admitted(FVM_Context *context, GlobalNative id)
{
    return caller_api_at_least(context, standard_sync_class(id) ? FVM_AVM2_API_FP11_5 : FVM_AVM2_API_FP11_4);
}


/* EN/RU: Report required public method metadata for id and key, or the no-method sentinel.
 * RU: Вернуть метаданные метода id/key либо признак отсутствия. */
size_t standard_worker_arity(GlobalNative id, const FVM_Value &key)
{
    if (standard_sync_class(id))
    {
        return standard_sync_arity(id, key);
    }
    if (id == NativeStandardWorker)
    {
        if (core_name(key, "start") || core_name(key, "terminate"))
        {
            return 0;
        }
        if (core_name(key, "getSharedProperty") || core_name(key, "createMessageChannel"))
        {
            return 1;
        }
        if (core_name(key, "setSharedProperty"))
        {
            return 2;
        }
    }
    if (id == NativeStandardWorkerDomain)
    {
        if (core_name(key, "createWorker"))
        {
            return 2;
        }
        if (core_name(key, "listWorkers"))
        {
            return 0;
        }
    }
    if (id == NativeStandardMessageChannel)
    {
        if (core_name(key, "send"))
        {
            return 2;
        }
        if (core_name(key, "receive"))
        {
            return 1;
        }
        if (core_name(key, "close"))
        {
            return 0;
        }
    }
    return FVM_AVM2_NO_METHOD;
}


/* EN/RU: Probe static or instance traits by exact key without allocating.
 * RU: Проверить статический или экземплярный трейт без выделения. */
bool standard_worker_member(GlobalNative id, bool instance, const FVM_Value &key)
{
    if (standard_sync_class(id))
    {
        return instance ? standard_sync_arity(id, key) != FVM_AVM2_NO_METHOD ||
            (id == NativeStandardCondition && core_name(key, "mutex")) : core_name(key, "isSupported");
    }
    if (instance)
    {
        return standard_worker_arity(id, key) != FVM_AVM2_NO_METHOD ||
            (id == NativeStandardWorker && (core_name(key,"state") || core_name(key,"isPrimordial"))) ||
            (id == NativeStandardMessageChannel && (core_name(key,"state") || core_name(key,"messageAvailable")));
    }
    if (id == NativeStandardMessageChannelState)
    {
        return core_name(key,"OPEN") || core_name(key,"CLOSING") || core_name(key,"CLOSED");
    }
    if (id == NativeStandardWorkerState)
    {
        return core_name(key,"NEW") || core_name(key,"RUNNING") || core_name(key,"TERMINATED");
    }
    return (id == NativeStandardWorker || id == NativeStandardWorkerDomain) &&
        (core_name(key,"current") || core_name(key,"isSupported"));
}


/* EN/RU: Map a locked snapshot phase to a borrowed string literal.
 * RU: Сопоставить снимок фазы с постоянной строкой. */
static const char *phase_name(StandardWorkerPhase phase)
{
    return phase == StandardNew ? "new" : phase == StandardRunning ? "running" : "terminated";
}


/* EN/RU: Raise a sealed property error in the caller heap.
 * RU: Возбудить ошибку свойства в куче вызывающего. */
static FVM_Result unavailable(FVM_Context *context)
{
    return raise_error(context, NativeReferenceError, "Worker member unavailable to this caller", FVM_AVM2_SEALED_READ_ERROR);
}


/* [GC:] EN: Read known traits of a rooted receiver; return NOT_FOUND for binding methods.
 * RU: Прочитать трейт удерживаемого объекта; NOT_FOUND для связывания метода. */
FVM_Result read_standard_worker(FVM_Context *context, const FVM_Value &receiver,
    GlobalNative id, bool instance, const FVM_Value &key, FVM_Value &out)
{
    if (!standard_worker_member(id, instance, key))
    {
        return FVM_NOT_FOUND;
    }
    if (!standard_worker_admitted(context, id))
    {
        return unavailable(context);
    }
    if (!instance && id == NativeStandardMessageChannelState)
    {
        return fvm_value_string(&out, standard_channel_phase_name(core_name(key,"OPEN") ? StandardChannelOpen :
            core_name(key,"CLOSING") ? StandardChannelClosing : StandardChannelClosed));
    }
    if (!instance && id == NativeStandardWorkerState)
    {
        return fvm_value_string(&out, phase_name(core_name(key,"NEW") ? StandardNew :
            core_name(key,"RUNNING") ? StandardRunning : StandardTerminated));
    }
    if (!instance && core_name(key,"isSupported"))
    {
        fvm_value_boolean(&out, !context->worker || context->standard_workers);
        return FVM_OK;
    }
    if (instance && standard_worker_arity(id,key) != FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    StandardWorkers *session = 0;
    if (!instance && context->worker && !context->standard_workers)
    {
        fvm_value_undefined(&out);
        out.type = FVM_VALUE_NULL;
        return FVM_OK;
    }
    const FVM_Result result = standard_worker_session(context, session);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!instance)
    {
        return id == NativeStandardWorker ? standard_worker_facade(context, *session, session->current, out) :
            standard_worker_domain(context, *session, out);
    }
    if (id == NativeStandardMessageChannel)
    {
        return read_standard_channel(context, *session, receiver, key, out);
    }
    if (standard_sync_class(id))
    {
        return read_standard_sync(context, *session, receiver, out);
    }
    StandardWorkerRecord *record = standard_worker_record(*session, receiver.object);
    if (!record)
    {
        return unavailable(context);
    }
    if (core_name(key,"isPrimordial"))
    {
        fvm_value_boolean(&out, record->index == 0);
        return FVM_OK;
    }
    StandardWorkerLock lock(*session->group);
    return fvm_value_string(&out, phase_name(standard_worker_phase(*record)));
}

/* [GC:] EN: Capture running IDs under lock; allocate local typed Vector after unlock.
 * RU: Снять ID работающих под lock; выделить локальный Vector после unlock. */
static FVM_Result list_workers(FVM_Context *context, StandardWorkers &session, FVM_Value &out)
{
    size_t ids[StandardWorkerLimit];
    size_t count = 0;
    {
        StandardWorkerLock lock(*session.group);
        for (size_t i = 0; i < session.group->count; ++i)
        {
            if (standard_worker_phase(*session.group->records[i]) == StandardRunning)
            {
                ids[count++] = i;
            }
        }
    }
    FVM_Result result = new_vector(context, VectorStandardWorkerType, count, false, out);
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ObjectRootScope root(context, out.object);
    VectorValue *vector = vector_value(context, out);
    for (size_t i = 0; i < count; ++i)
    {
        FVM_Value value;
        result = standard_worker_facade(context, session, ids[i], value);
        if (result != FVM_OK)
        {
            return result;
        }
        vector->elements.set(i, value);
    }
    return FVM_OK;
}


/* [GC:] EN: Dispatch rooted args and receiver in active script; return result or explicit failure.
 * RU: Диспетчеризация удерживаемых аргументов и получателя, результат или явный отказ. */
FVM_Result call_standard_worker(Script &script, const FVM_Value &receiver,
    GlobalNative id, const FVM_Value &key, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = script.context;
    const size_t arity = standard_worker_arity(id, key);
    if (arity == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    if (!standard_worker_admitted(context, id))
    {
        return unavailable(context);
    }
    if (count != arity && !(id == NativeStandardWorkerDomain && core_name(key,"createWorker") && count == 1) &&
        !(id == NativeStandardMessageChannel && ((core_name(key,"send") && count == 1) ||
            (core_name(key,"receive") && count == 0))) &&
        !(id == NativeStandardCondition && core_name(key, "wait") && count == 0))
    {
        return raise_error(context, NativeArgumentError, "Wrong Worker argument count", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    StandardWorkers *session = context->standard_workers;
    if (!session)
    {
        return unavailable(context);
    }
    if (standard_sync_class(id))
    {
        return call_standard_sync(context, *session, receiver, id, key, count, args, out);
    }
    if (id == NativeStandardWorkerDomain)
    {
        if (receiver.object != session->domain)
        {
            return unavailable(context);
        }
        return core_name(key,"listWorkers") ? list_workers(context, *session, out) :
            standard_worker_create(script, *session, args[0], out);
    }
    if (id == NativeStandardMessageChannel)
    {
        return call_standard_channel(script, *session, receiver, key, count, args, out);
    }
    StandardWorkerRecord *record = standard_worker_record(*session, receiver.object);
    if (!record)
    {
        return unavailable(context);
    }
    if (core_name(key,"createMessageChannel"))
    {
        return standard_channel_create(context, *session, *record, args[0], out);
    }
    if (core_name(key,"start"))
    {
        if (session->current)
        {
            return raise_error(context, NativeIllegalOperationError, "Only primordial Worker can launch", 1511);
        }
        const FVM_Result result = standard_worker_start(*record);
        fvm_value_undefined(&out);
        return result == FVM_INVALID_ARGUMENT ?
            raise_error(context, NativeIllegalOperationError, "Worker cannot be started twice", 1511) : result;
    }
    if (core_name(key,"terminate"))
    {
        bool stopped = false;
        const FVM_Result result = standard_worker_stop(*record, stopped);
        fvm_value_boolean(&out, stopped);
        return result;
    }
    if (args[0].type == FVM_VALUE_STRING)
    {
        const FVM_Result charged = charge_byte_array(script, fvm_value_string_size(&args[0]));
        if (charged != FVM_OK)
        {
            return charged;
        }
    }
    // EN: Charge the maximum detached string on reads before copying; writes charge exact bytes.
    // RU: До копирования при чтении учесть максимальную строку, при записи — точный размер.
    const size_t bytes = count == 1 ? StandardWorkerStringLimit :
        args[1].type == FVM_VALUE_STRING ? fvm_value_string_size(&args[1]) : 0;
    const FVM_Result charged = charge_byte_array(script, bytes);
    if (charged != FVM_OK)
    {
        return charged;
    }
    return standard_worker_property(context, *record, args[0], count == 2 ? &args[1] : 0, out);
}
}
