/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep Timer state consistent with the owner scheduler and its event callbacks.
 * RU: Согласовывать состояние Timer с очередью владельца и обработчиками событий.
 */
#include "timer.hpp"
#include "activation.hpp"
#include "host_bindings.hpp"
#include "loader_state.hpp"
#include "../core/numeric_constants.h"
#include "../standard/timer_constants.h"
#include "../standard/timer_schedule.hpp"
#include <limits>

namespace fvm_avm2
{
namespace
{
using namespace fvm_movieclip_storage;

const unsigned int DelayError = 2066;  /* Invalid Timer delay. */
const unsigned int OptionError = 2004; /* Negative Timer repeat count. */


/* EN: Number the fixed fields of a managed Timer.
 * RU: Пронумеровать фиксированные поля управляемого Timer. */
enum TimerSlot
{
    Delay,     /* Requested finite milliseconds as a Number. */
    Repeats,   /* Nonnegative configured repeat count, zero for indefinite. */
    Delivered, /* Number of ticks since reset, bounded by int.MAX_VALUE. */
    Pending    /* Context-local registration identifier or zero when stopped. */
};


/* EN: Compare the delivered and requested counts on a checked Timer.
 * RU: Сравнить число доставок и заданное число повторов у проверенного Timer. */
bool finished(const FVM_Object &timer)
{
    const double limit = load_slot(&timer, Repeats).number;
    return limit && load_slot(&timer, Delivered).number >= limit;
}


/* EN: Derive the poll deadline interval from a validated millisecond value.
 * RU: Получить интервал опроса из проверенной задержки в миллисекундах. */
double effective_delay(double delay)
{
    return delay < FVM_TIMERS_MIN_DELAY ? FVM_TIMERS_MIN_DELAY : delay;
}


/* EN: Check the finite nonnegative delay before touching the live registration.
 * RU: Проверить конечную неотрицательную задержку до изменения регистрации. */
FVM_Result check_delay(FVM_Context *context, double delay)
{
    return delay >= 0 && delay <= std::numeric_limits<double>::max() ? FVM_OK :
        raise_error(context, NativeError, "Timer delay is out of range", DelayError);
}


/* EN: Remove timer's live id under work, clearing the field on success.
 * RU: Снять регистрацию timer с бюджетом work и очистить поле при успехе. */
FVM_Result stop(FVM_Object &timer, FVM_ExecutionWorkScope &work)
{
    const unsigned long id = static_cast<unsigned long>(load_slot(&timer, Pending).number);
    const FVM_Result result = fvm_timer_cancel(timer.owner, id, work);
    if (result == FVM_OK)
    {
        timer.indexed[Pending] = number(0);
    }
    return result;
}
}


/* EN/RU: See timer.hpp. / См. timer.hpp. */
FVM_Object *timer_value(FVM_Context *context, const FVM_Value &value)
{
    FVM_Object *timer = value.type == FVM_VALUE_OBJECT ? value.object : 0;
    return timer && timer->owner == context && timer->resource_kind == FVM_RESOURCE_AVM2_TIMER ? timer : 0;
}


/* EN/RU: See timer.hpp. / См. timer.hpp. */
FVM_Result read_timer(const FVM_Object &timer, const FVM_Value &name, FVM_Value &out)
{
    if (load_name(name, "running"))
    {
        fvm_value_boolean(&out, load_slot(&timer, Pending).number != 0);
    }
    else if (load_name(name, "delay"))
    {
        out = load_slot(&timer, Delay);
    }
    else if (load_name(name, "repeatCount"))
    {
        out = load_slot(&timer, Repeats);
    }
    else if (load_name(name, "currentCount"))
    {
        out = load_slot(&timer, Delivered);
    }
    else
    {
        return FVM_NOT_FOUND;
    }
    return FVM_OK;
}


/* EN/RU: See timer.hpp. / См. timer.hpp. */
size_t timer_arity(const FVM_Value &name)
{
    return load_name(name, "start") || load_name(name, "stop") || load_name(name, "reset") ? 0 : FVM_AVM2_NO_METHOD;
}


/* [GC:] EN/RU: See timer.hpp. / См. timer.hpp. */
FVM_Result TimerOperation::construct(size_t count, const FVM_Value *args, FVM_Value &out)
{
    FVM_Context *context = frame_.script_.context;
    if (!count || count > 2)
    {
        return raise_error(context, NativeArgumentError, "Wrong number of Timer arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    FVM_Value delay = args[0], repeats = count > 1 ? args[1] : number(0);
    FVM_Result result = frame_.coerce_operand(delay, NumberType, FVM_AVM2_NO_CLASS);
    if (result == FVM_OK)
    {
        result = check_delay(context, delay.number);
    }
    if (result == FVM_OK)
    {
        result = frame_.coerce_operand(repeats, IntType, FVM_AVM2_NO_CLASS);
    }
    if (result != FVM_OK)
    {
        return result;
    }
    if (repeats.number < 0)
    {
        return raise_error(context, NativeArgumentError, "Timer repeat count must be nonnegative", OptionError);
    }
    FVM_Object *timer = 0;
    result = fvm_object_create(context, &timer);
    if (result == FVM_OK)
    {
        timer->resource_kind = FVM_RESOURCE_AVM2_TIMER;
        timer->indexed[Delay] = delay;
        timer->indexed[Repeats] = repeats;
        timer->indexed[Delivered] = number(0);
        timer->indexed[Pending] = number(0);
        out = object(timer);
    }
    return result;
}


/* EN/RU: See timer.hpp. / См. timer.hpp. */
FVM_Result TimerOperation::write(FVM_Object &timer, const FVM_Value &name, const FVM_Value &value)
{
    FVM_Context *context = timer.owner;
    const bool delay = load_name(name, "delay");
    if (!delay && !load_name(name, "repeatCount"))
    {
        FVM_Value ignored;
        return read_timer(timer, name, ignored) == FVM_OK ?
            raise_error(context, NativeReferenceError, "Timer property is read-only", FVM_AVM2_READ_ONLY_ERROR) :
            FVM_NOT_FOUND;
    }
    FVM_Value converted = value;
    FVM_Result result = frame_.coerce_operand(converted, delay ? NumberType : IntType, FVM_AVM2_NO_CLASS);
    if (result != FVM_OK)
    {
        return result;
    }
    if (delay)
    {
        result = check_delay(context, converted.number);
        const unsigned long id = static_cast<unsigned long>(load_slot(&timer, Pending).number);
        if (result == FVM_OK && id && converted.number != load_slot(&timer, Delay).number)
        {
            FVM_ScheduledCall *record = fvm_timer_pending(context, id);
            result = record ? fvm_timer_restart(context, *record, effective_delay(converted.number)) : FVM_ERROR;
        }
    }
    else if (converted.number < 0)
    {
        return raise_error(context, NativeArgumentError, "Timer repeat count must be nonnegative", OptionError);
    }
    else if (converted.number && load_slot(&timer, Delivered).number >= converted.number)
    {
        result = stop(timer, frame_.script_.work);
    }
    if (result == FVM_OK)
    {
        timer.indexed[delay ? Delay : Repeats] = converted;
    }
    return result;
}


/* EN/RU: See timer.hpp. / См. timer.hpp. */
FVM_Result TimerOperation::method(FVM_Object &timer, const FVM_Value &name, size_t count, FVM_Value &out)
{
    if (timer_arity(name) == FVM_AVM2_NO_METHOD)
    {
        return FVM_NOT_FOUND;
    }
    if (count)
    {
        return raise_error(timer.owner, NativeArgumentError, "Timer method takes no arguments", FVM_AVM2_ARGUMENT_COUNT_ERROR);
    }
    fvm_value_undefined(&out);
    FVM_ExecutionWorkScope &work = frame_.script_.work;
    if (load_name(name, "start"))
    {
        if (load_slot(&timer, Pending).number || finished(timer))
        {
            return FVM_OK;
        }
        unsigned long id = 0;
        const FVM_Result result = schedule_timer(timer, effective_delay(load_slot(&timer, Delay).number), true, 0, 0, work, id);
        if (result == FVM_OK)
        {
            timer.indexed[Pending] = number(id);
        }
        return result;
    }
    const FVM_Result result = stop(timer, work);
    if (result == FVM_OK && load_name(name, "reset"))
    {
        timer.indexed[Delivered] = number(0);
    }
    return result;
}


/* [GC:] EN/RU: See timer.hpp. / См. timer.hpp. */
FVM_Result fire_timer(FVM_Object &timer, unsigned long id, FVM_ExecutionWorkScope &work)
{
    if (load_slot(&timer, Pending).number != static_cast<double>(id))
    {
        return FVM_OK;
    }
    const double count = load_slot(&timer, Delivered).number;
    if (finished(timer) || count >= FVM_INT32_MAX_NUMBER)
    {
        return stop(timer, work);
    }
    timer.indexed[Delivered] = number(count + 1);
    const FVM_Result delivery = dispatch_native_event(timer, TimerTick, work);
    if (load_slot(&timer, Pending).number != static_cast<double>(id) || !finished(timer))
    {
        return delivery;
    }
    const FVM_Result cancelled = stop(timer, work);
    if (delivery != FVM_OK || cancelled != FVM_OK)
    {
        return delivery != FVM_OK ? delivery : cancelled;
    }
    return dispatch_native_event(timer, TimerComplete, work);
}
}
