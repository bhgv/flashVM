/* Copyright (c) 2026 bhgv
 * [GC:] EN: Schedule AS3 functions, snapshot their arguments and expose the shared clock.
 * RU: Планировать функции AS3, сохранять аргументы и предоставлять общие часы.
 */
#include "timer.hpp"
#include "activation.hpp"
#include "bound_method.hpp"
#include "host_bindings.hpp"
#include "native_lease_call.hpp"
#include "loader_state.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../standard/timer_constants.h"
#include "../standard/timer_schedule.hpp"
#include "flashvm/execution.h"

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;


/* EN: Describe a timed utility and the number of its declared arguments.
 * RU: Описать утилиту таймера и число её объявленных аргументов. */
struct Utility
{
    const char *name; /* Exact public spelling in flash.utils. */
    size_t arity;    /* Required arguments, before any rest parameters. */
};

const Utility Utilities[] = {
    {"getTimer", 0}, {"setTimeout", 2}, {"setInterval", 2}, {"clearTimeout", 1}, {"clearInterval", 1}
}; /* Indexed by the contiguous NativeGetTimer family. */
}


/* EN/RU: See timer.hpp. / См. timer.hpp. */
GlobalNative timer_utility(const FVM_Value &name)
{
    for (size_t i = 0; i < sizeof(Utilities) / sizeof(*Utilities); ++i)
    {
        if (load_name(name, Utilities[i].name))
        {
            return static_cast<GlobalNative>(NativeGetTimer + i);
        }
    }
    return NoNative;
}


/* EN/RU: See timer.hpp. / См. timer.hpp. */
bool is_timer_utility(GlobalNative id)
{
    return id >= NativeGetTimer && id <= NativeClearInterval;
}


/* [GC:] EN/RU: See timer.hpp. / См. timer.hpp. */
FVM_Result bind_timer_utility(Script &script, GlobalNative id, FVM_Value &out)
{
    const Utility &method = Utilities[id - NativeGetTimer];
    FVM_Value key;
    const FVM_Result result = fvm_value_string(&key, method.name);
    return result == FVM_OK ? bind_core_method(script, script.global(), key, method.arity, out) : result;
}


/* [GC:] EN/RU: See timer.hpp. / См. timer.hpp. */
FVM_Result schedule_timer(FVM_Object &target, double delay, bool repeat, size_t count, const FVM_Value *args,
                          FVM_ExecutionWorkScope &work, unsigned long &out)
{
    FVM_Context *context = target.owner;
    if (count > FVM_TIMERS_MAX_ARGUMENTS)
    {
        return FVM_UNSUPPORTED;
    }
    FVM_ScheduledCall record;
    FVM_ValueVectorRootScope roots(context, record.values);
    record.delay = delay;
    record.repeat = repeat;
    FVM_Result result = fvm_timer_snapshot(context, record, object(&target), work);
    if (result == FVM_OK)
    {
        FVM_Value dispatch;
        if (fvm_native_lease_function(&target))
        {
            fvm_value_boolean(&dispatch, 1);
        }
        else
        {
            fvm_value_undefined(&dispatch);
        }
        result = fvm_timer_snapshot(context, record, dispatch, work);
    }
    for (size_t i = 0; result == FVM_OK && i < count; ++i)
    {
        result = work.step();
        if (result == FVM_OK)
        {
            result = fvm_timer_snapshot(context, record, args[i], work);
        }
    }
    return result == FVM_OK ? fvm_timer_publish(context, record, work, out) : result;
}


/* [GC:] EN/RU: See timer.hpp. / См. timer.hpp. */
FVM_Result TimerOperation::utility(GlobalNative id, size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    const Utility &method = Utilities[id - NativeGetTimer];
    const bool schedule = id == NativeSetTimeout || id == NativeSetInterval;
    if (count < method.arity || (!schedule && count != method.arity))
    {
        return raise_error(context, NativeArgumentError, "Wrong number of timer arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    if (id == NativeGetTimer)
    {
        const FVM_Result result = fvm_exec_get_time(context, &out);
        return result == FVM_OK ? coerce(context, out, IntType) : result;
    }
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    if (!schedule)
    {
        FVM_Value key = args[0];
        const FVM_Result result = frame_.coerce_operand(key, UIntType, FVM_AVM2_NO_CLASS);
        if (result != FVM_OK)
        {
            return result;
        }
        fvm_value_undefined(&out);
        const unsigned long registration = static_cast<unsigned long>(key.number);
        FVM_ScheduledCall *record = fvm_timer_pending(context, registration);
        return record && !record->posted && !record->method &&
            (record->values[0].object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION ||
                fvm_timer_is_avm2_lease(*record)) ?
            fvm_timer_cancel(context, registration, work) : FVM_OK;
    }
    FVM_Value callback = args[0], delay = args[1];
    FVM_Result result = frame_.coerce_operand(callback, FunctionType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    if (callback.type != FVM_VALUE_OBJECT)
    {
        return raise_error(context, NativeTypeError, "Timer callback must be a Function", FVM_AVM2_COERCION_ERROR);
    }
    result = frame_.coerce_operand(delay, NumberType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    if (!(delay.number <= FVM_TIMERS_MAX_DELAY))
    {
        return raise_error(context, NativeRangeError, "Timer utility delay is out of range", 2004);
    }
    const double interval = delay.number >= FVM_TIMERS_MIN_DELAY ? delay.number : FVM_TIMERS_MIN_DELAY;
    unsigned long registration = 0;
    result = schedule_timer(*callback.object, interval, id == NativeSetInterval, count - method.arity,
        args + method.arity, work, registration);
    if (result == FVM_OK)
    {
        fvm_value_number(&out, static_cast<double>(registration));
    }
    return result;
}
}
