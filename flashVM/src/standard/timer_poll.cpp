/* Copyright (c) 2026 bhgv
 * [GC:] EN: Sample and deliver owner-thread scheduled work under one execution budget.
 * RU: Снимать время и доставлять запланированные вызовы с общим бюджетом владельца.
 */
#include "async_tasks.hpp"
#include "stage_update.hpp"
#include "timer_schedule.hpp"
#include "timer_constants.h"
#include "flashvm/timers.h"
#include "flashvm/execution.h"
#include "../core/value_vector_root_scope.hpp"
#include "../gc/common/raw_roots.hpp"
#include "../core/execution_work_scope.hpp"
#include "../avm2/bound_method.hpp"
#include "../avm2/timer.hpp"
#include "../avm2/shader_job_async.hpp"
#include <cmath>
#include <limits>
#include <new>

namespace
{


/* Sample elapsed time only if the context owns a timed callback. Posts use
 * deadline zero and the next poll snapshot. The queue is owner-local and
 * bounded by FVM_TIMERS_MAX_PENDING. Return the platform clock status. */
FVM_Result sample_scheduled_clock(FVM_Context *c)
{
    for (fvm_detail::map<unsigned long, FVM_ScheduledCall *>::const_iterator it = c->scheduled_calls.begin();
         it != c->scheduled_calls.end(); ++it)
    {
        if (!it->second->posted)
        {
            FVM_Value clock;
            return fvm_exec_get_time(c, &clock);
        }
    }
    return FVM_OK;
}


/* [GC:] EN: Own the active snapshot's root scope from delivery until return.
 * Account for its actual loss only when the schedule entry no longer exists:
 * a one-shot or self-cancelled call. A live interval still owns the same roots.
 * RU: Удерживать корни активного снимка до возврата. Учесть их снятие только
 * при исчезновении записи очереди (одноразовый или самоотменившийся вызов).
 * Действующий интервал сохраняет те же корни. */
class ActiveTimerRoots
{
    FVM_Context *context_;                 /* Owner of the queue / Владелец очереди. */
    unsigned long id_;                     /* Never reused ID / Неповторяемый ID. */
    const FVM_ScheduledCall &record_;      /* Snapshot outlives this scope / Живой снимок. */
    FVM_ValueVectorRootScope roots_;       /* Retains copied values / Корни копии. */
    ActiveTimerRoots(const ActiveTimerRoots &);
    ActiveTimerRoots &operator=(const ActiveTimerRoots &);

public:


    /* [GC:] EN: Link this prepared snapshot without allocation or guest calls.
     * RU: Связать готовый снимок без выделений и исполнения гостя. */
    ActiveTimerRoots(FVM_Context *context, unsigned long id, const FVM_ScheduledCall &record)
        : context_(context), id_(id), record_(record), roots_(context, record.values)
    {
    }


    /* [GC:] EN: After a collecting callback returns, the active snapshot can
     * be the last owner. Queue cancellation may already have been collected;
     * charge now as well. A still-pending repeat needs no notification.
     * RU: После сборки внутри callback снимок может остаться последним корнем.
     * Долг отмены очереди уже мог быть принят; учесть снятие сейчас.
     * Остающийся в очереди интервал не требует уведомления. */
    ~ActiveTimerRoots()
    {
        if (!fvm_timer_pending(context_, id_))
        {
            fvm_gc_retire_raw_values(context_, record_.values);
        }
    }
};


/* Prevent nested polls and context teardown throughout snapshot construction and delivery. */
class DispatchScope
{
    FVM_Context *context_;                           /* Owning context whose active delivery flag is borrowed. */
    DispatchScope(const DispatchScope &);            /* Keep flag ownership unique. */
    DispatchScope &operator=(const DispatchScope &); /* Keep restoration nesting unambiguous. */

  public:


    /* Enter after checking the context and rejecting a previous active poll. */
    explicit DispatchScope(FVM_Context *c) : context_(c)
    {
        c->timers_dispatching = true;
    }


    /* Restore on normal return, callback status and allocation unwinding. */
    ~DispatchScope()
    {
        context_->timers_dispatching = false;
    }
};
}


/* Return a capped, upward-rounded wakeup hint without mutating or invoking pending calls. */
extern "C" FVM_Result
fvm_timers_next_delay(FVM_Context *c, unsigned long max_wait_ms, unsigned long *wait_ms, int *pending)
{
    if (!fvm_timer_owner(c) || !wait_ms || !pending)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (c->player9_system_paused)
    {
        *wait_ms = max_wait_ms;
        *pending = 0;
        return FVM_OK;
    }


    FVM_ExecutionWorkScope work(c);
    unsigned long wait = max_wait_ms;
    if (!c->scheduled_calls.empty())
    {
        FVM_Result result = sample_scheduled_clock(c);
        if (result != FVM_OK)
        {
            return result;
        }
        /* Start with a real deadline: large elapsed values can round an accepted delay upward. */
        double nearest = c->scheduled_calls.begin()->second->deadline - c->timer_elapsed_ms;
        for (fvm_detail::map<unsigned long, FVM_ScheduledCall *>::iterator it = c->scheduled_calls.begin();
             it != c->scheduled_calls.end();
             ++it)
        {
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            double remaining = fvm_timer_revoked_lease(*it->second) ? 0 : it->second->deadline - c->timer_elapsed_ms;
            if (remaining < nearest)
            {
                nearest = remaining;
            }
        }
        /* A due record returns zero; submillisecond remainders must not cause an early busy loop. */
        double rounded = nearest <= 0 ? 0 : std::ceil(nearest);
        /* Keep conversion inside the host integer range, including unusually large clock steps. */
        if (rounded < (double)std::numeric_limits<unsigned long>::max())
        {
            unsigned long candidate = (unsigned long)rounded;
            if (candidate < wait)
            {
                wait = candidate;
            }
        }
    }
    /* Publish both outputs only after the entire clock/scan/work operation succeeds. */
    *wait_ms = c->shader_jobs ? 0 : wait;
    *pending = c->shader_jobs || !c->scheduled_calls.empty() ? 1 : 0;
    return FVM_OK;
}


/* Snapshot eligibility once, then consume/rearm each still-live call before invoking user code. */
extern "C" FVM_Result fvm_timers_poll(FVM_Context *c, unsigned int *delivered)
{
    if (!fvm_timer_owner(c) || !delivered || c->timers_dispatching || c->avm2_running)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *delivered = 0;
    if (c->player9_system_paused)
    {
        return FVM_OK;
    }
    FVM_Result exchanged = fvm_async_tasks_exchange(c, true);
    if (exchanged != FVM_OK)
    {
        return exchanged;
    }
    fvm_async_tasks_reap(c, false);
    try
    {


        DispatchScope dispatch(c);
        c->async_event_pending = false;

        const FVM_Result sound = fvm_script_sound_poll(c);
        if (sound != FVM_OK)
        {
            return sound;
        }

        FVM_ExecutionWorkScope work(c);
        FVM_Result result = FVM_OK;
        if (!c->scheduled_calls.empty())
        {
            result = sample_scheduled_clock(c);
            if (result != FVM_OK)
            {
                return result;
            }
        }
        const double now = c->timer_elapsed_ms;
        fvm_detail::vector<unsigned long> due;
        for (fvm_detail::map<unsigned long, FVM_ScheduledCall *>::iterator it = c->scheduled_calls.begin();
             it != c->scheduled_calls.end();
             ++it)
        {
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            if (it->second->deadline <= now || fvm_timer_revoked_lease(*it->second))
            {
                due.push_back(it->first);
            }
        }
        /* EN: Capture due timer IDs before any ShaderEvent listener can
         * register a new timed callback in this poll.
         * RU: Снять готовые ID таймеров до того, как слушатель ShaderEvent
         * сможет зарегистрировать новый таймер в текущем опросе. */
        result = fvm_avm2::poll_shader_jobs(c, work);
        if (result != FVM_OK)
        {
            return result;
        }
        for (size_t i = 0; i < due.size() && !c->player9_system_paused; ++i)
        {
            fvm_detail::map<unsigned long, FVM_ScheduledCall *>::iterator found = c->scheduled_calls.find(due[i]);
            if (found == c->scheduled_calls.end())
            {
                continue;
            }
            result = work.step();
            if (result != FVM_OK)
            {
                return result;
            }
            /* EN: A revoked AS3 lease is no longer scheduled, even if its old
             * deadline has not arrived. Cancel with the same queue budget.
             * RU: Отозванный lease AS3 больше не планируется даже до срока;
             * отменить с тем же бюджетом очереди. */
            if (fvm_timer_revoked_lease(*found->second))
            {
                result = fvm_timer_cancel(c, due[i], work);
                if (result != FVM_OK)
                {
                    return result;
                }
                continue;
            }
            if (found->second->deadline > now)
            {
                continue;
            }
            /* Precharge the bounded active snapshot before any consumption or rearming. */
            for (size_t j = 0;
                 j < found->second->values.size() + (found->second->repeat ? 0 : c->scheduled_calls.size());
                 ++j)
            {
                result = work.step();
                if (result != FVM_OK)
                {
                    return result;
                }
            }


            FVM_ScheduledCall active(*found->second);


            /* [GC:] Active arguments and target survive self-cancellation and collecting callbacks. */
            ActiveTimerRoots roots(c, due[i], active);
            if (active.repeat)
            {
                double next = now + active.delay;
                if (!(next > now))
                {
                    return FVM_UNSUPPORTED;
                }
                found->second->deadline = next;
            }
            else
            {
                delete found->second;
                c->scheduled_calls.erase(due[i]);
            }
            ++*delivered;
            FVM_Value ignored;
            unsigned argc = (unsigned)(active.values.size() - FVM_TIMERS_ARGUMENT_OFFSET);
            const FVM_Value *argv = argc ? &active.values[FVM_TIMERS_ARGUMENT_OFFSET] : 0;


            FVM_StageUpdateEventScope redraw(c, active.repeat || active.posted);
            if (active.method)
            {
                result = fvm_exec_call_method(c, 0, &active.values[0], &active.values[1], 0, argc, argv, &ignored);
            }
            else if (active.values[0].object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION ||
                fvm_timer_is_avm2_lease(active))
            {
                result = fvm_avm2::deliver_function(active.values[0].object, argc, argv, work);
            }
            else if (active.values[0].object->resource_kind == FVM_RESOURCE_AVM2_TIMER)
            {
                result = fvm_avm2::fire_timer(*active.values[0].object, due[i], work);
            }
            else
            {
                result = fvm_function_invoke(c, active.values[0].object, 0, argc, argv, &ignored);
            }
            if (result != FVM_OK)
            {
                fvm_async_tasks_exchange(c, false);
                return result;
            }
        }
        fvm_async_tasks_exchange(c, false);
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
