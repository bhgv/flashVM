/* Copyright (c) 2026 bhgv
 * [GC:] EN: Prepare and publish bounded owner-local callback records shared by both VMs.
 * RU: Подготавливать ограниченные записи из отложенных вызовов для обеих VM.
 */
#include "timer_schedule.hpp"
#include "timer_constants.h"
#include "../core/native_lease_internal.hpp"
#include "../core/string_internal.hpp"
#include "../core/execution_work_scope.hpp"
#include "../gc/common/raw_roots.hpp"
#include "flashvm/execution.h"
#include <limits>


/* EN/RU: See timer_schedule.hpp. / См. timer_schedule.hpp. */
bool fvm_timer_is_avm2_lease(const FVM_ScheduledCall &record)
{
    return !record.posted && !record.method && record.values.size() >= FVM_TIMERS_ARGUMENT_OFFSET &&
        record.values[1].type == FVM_VALUE_BOOLEAN && record.values[1].boolean;
}


/* EN/RU: See timer_schedule.hpp. / См. timer_schedule.hpp. */
bool fvm_timer_revoked_lease(const FVM_ScheduledCall &record)
{
    return fvm_timer_is_avm2_lease(record) && !fvm_native_lease_active(record.values[0].object);
}


/* [GC:] EN/RU: See timer_schedule.hpp. / См. timer_schedule.hpp. */
FVM_Result fvm_timer_snapshot(FVM_Context *c, FVM_ScheduledCall &record, const FVM_Value &value, FVM_ExecutionWorkScope &work)
{
    FVM_Result valid = fvm_validate_value(c, &value);
    if (valid != FVM_OK)
    {
        return valid;
    }
    size_t length = value.type == FVM_VALUE_STRING ? fvm_string_size(value) : 0;
    if (value.type == FVM_VALUE_STRING)
    {
        for (size_t i = 0; i < length; ++i)
        {
            FVM_Result charged = work.step();
            if (charged != FVM_OK)
            {
                return charged;
            }
        }
    }
    record.values.push_back(value);
    return fvm_native_result(c, FVM_OK, &record.values[record.values.size() - 1]);
}


/* EN/RU: See timer_schedule.hpp. / См. timer_schedule.hpp. */
FVM_Result fvm_timer_restart(FVM_Context *context, FVM_ScheduledCall &record, double delay)
{
    FVM_Value clock;
    const FVM_Result result = fvm_exec_get_time(context, &clock);
    if (result != FVM_OK)
    {
        return result;
    }
    const double deadline = context->timer_elapsed_ms + delay;
    if (!(deadline > context->timer_elapsed_ms && deadline <= std::numeric_limits<double>::max()))
    {
        return FVM_UNSUPPORTED;
    }
    record.delay = delay;
    record.deadline = deadline;
    return FVM_OK;
}


/* [GC:] EN/RU: See timer_schedule.hpp. / См. timer_schedule.hpp. */
FVM_Result fvm_timer_publish(FVM_Context *context, FVM_ScheduledCall &record, FVM_ExecutionWorkScope &work,
                             unsigned long &id)
{
    if (context->scheduled_calls.size() >= FVM_TIMERS_MAX_PENDING || context->last_timer_id == FVM_TIMERS_MAX_ID)
    {
        return FVM_ERROR;
    }
    FVM_Result result = record.posted ? FVM_OK : fvm_timer_restart(context, record, record.delay);
    if (result == FVM_OK)
    {
        result = work.step();
    }
    if (result != FVM_OK)
    {
        return result;
    }
    FVM_ScheduledCall *published = new FVM_ScheduledCall(record);
    const unsigned long next = context->last_timer_id + 1;
    try
    {
        context->scheduled_calls[next] = published;
    }
    catch (...)
    {
        delete published;
        throw;
    }
    context->last_timer_id = id = next;
    return FVM_OK;
}


/* EN/RU: See timer_schedule.hpp. / См. timer_schedule.hpp. */
FVM_ScheduledCall *fvm_timer_pending(FVM_Context *context, unsigned long id)
{
    const fvm_detail::map<unsigned long, FVM_ScheduledCall *>::const_iterator found = context->scheduled_calls.find(id);
    return found == context->scheduled_calls.end() ? 0 : found->second;
}


/* EN/RU: See timer_schedule.hpp. / См. timer_schedule.hpp. */
FVM_Result fvm_timer_cancel(FVM_Context *context, unsigned long id, FVM_ExecutionWorkScope &work)
{
    FVM_ScheduledCall *record = fvm_timer_pending(context, id);
    if (!record)
    {
        return FVM_OK;
    }
    for (size_t i = 0; i < record->values.size() + context->scheduled_calls.size(); ++i)
    {
        const FVM_Result result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
    }
    // [GC:] EN: Charge the removed queue's roots only after admission to cancel.
    // RU: Учесть снятые корни очереди лишь после успешного допуска отмены.
    fvm_gc_retire_raw_values(context, record->values);
    context->scheduled_calls.erase(id);
    delete record;
    return FVM_OK;
}
