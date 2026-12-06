/* FlashVM: shared execution accounting and safe-point polling for interpreter/generated code. */
#include "../../core/runtime.hpp"
#include "flashvm/execution.h"
#include "../../gc/background/background.h"
#include "../../core/worker_context.h"
#include "../../jit/mode_internal.hpp"
#include "../../standard/async_capture.hpp"
#include "flashvm/timers.h"
#include <limits>
#include <new>


/* [GC:] Poll only where the caller has published every live managed value as a root. */
extern "C" FVM_Result
fvm_exec_checkpoint(FVM_Context *c, unsigned long units, unsigned long location, unsigned int flags)
{
    if (!c || c->destroying || !c->avm1_execution_depth || (flags & ~FVM_EXEC_POLL))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        fvm_debug_update_location(c, location);
        fvm_execution_trace_step(c, location);
        if (units > std::numeric_limits<unsigned long>::max() - c->avm1_steps)
        {
            return FVM_ERROR;
        }
        c->avm1_steps += units;
        if (c->runtime->config.instruction_limit && c->avm1_steps > c->runtime->config.instruction_limit)
        {
            return FVM_ERROR;
        }
        if (flags & FVM_EXEC_POLL)
        {
            if (c->worker)
            {
                FVM_Result status = fvm_worker_checkpoint(c, c->worker);
                if (status != FVM_OK)
                {
                    return status;
                }
            }
            if (c->async_capture && !c->timers_dispatching)
            {
                FVM_Result status = fvm_async_capture_poll(c);
                if (status == FVM_OK && c->async_event_pending)
                {
                    unsigned delivered;
                    status = fvm_timers_poll(c, &delivered);
                }
                if (status != FVM_OK)
                {
                    return status;
                }
            }
            if (!c->gc_collecting)
            {
                FVM_Result collected = fvm_gc_background_step(c, 0);
                if (collected != FVM_OK)
                {
                    return collected;
                }
            }
        }
        return fvm_debug_breakpoint_poll(c);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
