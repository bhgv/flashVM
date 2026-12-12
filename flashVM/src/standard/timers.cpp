/* Copyright (c) 2026 bhgv
 * [GC:] EN: Register and cancel legacy timers and explicit Async posts.
 * RU: Регистрировать и отменять таймеры AS1/AS2 и вызовы Async.post.
 */
#include "async_tasks.hpp"
#include "timers.hpp"
#include "timer_constants.h"
#include "timer_schedule.hpp"
#include "flashvm/timers.h"
#include "flashvm/async.h"
#include "flashvm/gc.h"
#include "flashvm/execution.h"
#include "../core/runtime.hpp"
#include "../core/string_internal.hpp"
#include "../core/value_vector_root_scope.hpp"
#include "../core/execution_work_scope.hpp"
#include "../avm1/coercion.hpp"
#include <cmath>
#include <new>

namespace
{


/* Initialize builtin outputs and enforce availability at invocation, including install-before-load. */
FVM_Result prepare(FVM_Context *c, unsigned version, unsigned count, const FVM_Value *args, FVM_Value *out)
{
    if (!out)
    {
        return FVM_INVALID_ARGUMENT;
    }
    fvm_value_undefined(out);
    if (!fvm_timer_owner(c) || (count && !args))
    {
        return FVM_INVALID_ARGUMENT;
    }
    return c->swf_loaded && c->swf_info.version < version ? FVM_UNSUPPORTED : FVM_OK;
}


/* Stage a complete record before publishing its never-reused context-local identity. */
FVM_Result schedule(FVM_Context *c, unsigned count, const FVM_Value *args, FVM_Value *out, bool repeat, bool posted = false)
{
    FVM_Result result = prepare(c, posted ? 0 : (repeat ? FVM_TIMERS_INTERVAL_VERSION : FVM_TIMERS_TIMEOUT_VERSION), count, args, out);
    if (result != FVM_OK)
    {
        return result;
    }
    if (count < FVM_TIMERS_ARGUMENT_OFFSET)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (args[0].type != FVM_VALUE_OBJECT || !args[0].object || args[0].object->owner != c)
    {
        return FVM_INVALID_ARGUMENT;
    }
    const bool avm2 = posted && args[0].object->resource_kind == FVM_RESOURCE_AVM2_FUNCTION;
    const bool method = !avm2 && !args[0].object->invocable.callback;
    unsigned offset = FVM_TIMERS_ARGUMENT_OFFSET;
    if (method)
    {
        if (!repeat || count <= FVM_TIMERS_ARGUMENT_OFFSET || args[1].type != FVM_VALUE_STRING ||
            !fvm_string_size(args[1]))
        {
            return FVM_UNSUPPORTED;
        }
        ++offset;
    }
    if (count - offset > FVM_TIMERS_MAX_ARGUMENTS)
    {
        return FVM_UNSUPPORTED;
    }
    try
    {


        FVM_ExecutionWorkScope work(c);
        FVM_ScheduledCall record;


        /* [GC:] Retain copied values through user delay conversion and all partial preparation. */
        FVM_ValueVectorRootScope roots(c, record.values);
        result = fvm_timer_snapshot(c, record, args[0], work);
        FVM_Value name;
        fvm_value_undefined(&name);
        if (result == FVM_OK)
        {
            result = fvm_timer_snapshot(c, record, method ? args[1] : name, work);
        }
        for (unsigned i = offset; result == FVM_OK && i < count; ++i)
        {
            result = work.step();
            if (result == FVM_OK)
            {
                result = fvm_timer_snapshot(c, record, args[i], work);
            }
        }
        if (result != FVM_OK)
        {
            return result;
        }
        double delay = 0;
        result = posted ? FVM_OK : fvm_avm1_number(c, &args[offset - 1], &delay);
        if (result != FVM_OK)
        {
            return result;
        }
        /* Unsupported timing inputs are explicit, rather than silently invented Player rules. */
        if (!posted && !(delay >= FVM_TIMERS_MIN_DELAY && delay <= FVM_TIMERS_MAX_DELAY))
        {
            return FVM_UNSUPPORTED;
        }
        record.delay = std::floor(delay);
        record.posted = posted;
        record.repeat = repeat;
        record.method = method;
        unsigned long id = 0;
        result = fvm_timer_publish(c, record, work, id);
        if (result == FVM_OK)
        {
            fvm_value_number(out, (double)id);
        }
        return result;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Cancel only after numeric coercion and work preflight; missing identifiers are harmless. */
FVM_Result cancel(FVM_Context *c, unsigned count, const FVM_Value *args, FVM_Value *out, unsigned version)
{
    FVM_Result result = prepare(c, version, count, args, out);
    if (result != FVM_OK || !count)
    {
        return result;
    }
    try
    {


        FVM_ExecutionWorkScope work(c);
        double id = 0;
        result = fvm_avm1_number(c, &args[0], &id);
        if (result != FVM_OK)
        {
            return result;
        }
        result = work.step();
        if (result != FVM_OK)
        {
            return result;
        }
        if (!(id >= 1 && id <= (double)FVM_TIMERS_MAX_ID) || std::floor(id) != id)
        {
            return FVM_OK;
        }
        FVM_ScheduledCall *record = fvm_timer_pending(c, (unsigned long)id);
        if (record && record->values[0].object->resource_kind == FVM_RESOURCE_AVM2_TIMER)
        {
            return FVM_OK;
        }
        return fvm_timer_cancel(c, (unsigned long)id, work);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


}


/* Register periodic work with Function and object/method overloads. */
FVM_Result
fvm_builtin_set_interval(FVM_Context *c, FVM_Object *, unsigned n, const FVM_Value *a, FVM_Value *out, void *)
{
    return schedule(c, n, a, out, true);
}


/* Apply the SWF6 cancellation gate; IDs share the same context-local namespace. */
FVM_Result
fvm_builtin_clear_interval(FVM_Context *c, FVM_Object *, unsigned n, const FVM_Value *a, FVM_Value *out, void *)
{
    return cancel(c, n, a, out, FVM_TIMERS_INTERVAL_VERSION);
}


/* Register one-shot Function work under SWF8 availability. */
FVM_Result fvm_builtin_set_timeout(FVM_Context *c, FVM_Object *, unsigned n, const FVM_Value *a, FVM_Value *out, void *)
{
    return schedule(c, n, a, out, false);
}


/* Apply the SWF8 cancellation gate to a scheduled identifier. */
FVM_Result
fvm_builtin_clear_timeout(FVM_Context *c, FVM_Object *, unsigned n, const FVM_Value *a, FVM_Value *out, void *)
{
    return cancel(c, n, a, out, FVM_TIMERS_TIMEOUT_VERSION);
}


/* [GC:] Release retained pending values before heap objects are finalized; never invoke callbacks. */
void fvm_timers_cleanup(FVM_Context *c)
{
    for (fvm_detail::map<unsigned long, FVM_ScheduledCall *>::iterator it = c->scheduled_calls.begin();
         it != c->scheduled_calls.end();
         ++it)
    {
        delete it->second;
    }
    c->scheduled_calls.clear();
}


/* Post a borrowed same-context Function and copied args for the next owner poll.
 * Outputs remain unchanged on failure. No movie/frame clock advancement occurs;
 * the existing bounded scheduler supplies roots, cancellation and error handling. */
extern "C" FVM_Result fvm_async_post(FVM_Context *c, FVM_Object *callback, unsigned count,
                                    const FVM_Value *args, unsigned long *id)
{
    if (!id || count > FVM_TIMERS_MAX_ARGUMENTS || (count && !args))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value values[FVM_TIMERS_MAX_ARGUMENTS + FVM_TIMERS_ARGUMENT_OFFSET];
    fvm_value_undefined(&values[0]);
    values[0].type = FVM_VALUE_OBJECT;
    values[0].object = callback;
    fvm_value_number(&values[1], 0);
    for (unsigned i = 0; i < count; ++i)
    {
        values[i + FVM_TIMERS_ARGUMENT_OFFSET] = args[i];
    }
    FVM_Value result;
    FVM_Result status = schedule(c, count + FVM_TIMERS_ARGUMENT_OFFSET, values, &result, false, true);
    if (status == FVM_OK)
    {
        *id = (unsigned long)result.number;
    }
    return status;
}


/* Cancel a shared context-local scheduled ID; missing IDs are harmless.
 * The call is synchronous, owner-only, with no frame advancement or callbacks. */
extern "C" FVM_Result fvm_async_cancel(FVM_Context *c, unsigned long id)
{
    if (id > FVM_TIMERS_MAX_ID)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_Value value;
    FVM_Value ignored;
    fvm_value_number(&value, (double)id);
    return cancel(c, 1, &value, &ignored, 0);
}


/* Script Async.post(callback,...args); successful output is its exact numeric ID.
 * Borrowed arguments are copied/rooted by the scheduler; no inline invocation. */
FVM_Result fvm_builtin_async_post(FVM_Context *c, FVM_Object *, unsigned count,
                                 const FVM_Value *args, FVM_Value *out, void *)
{
    FVM_Result status = prepare(c, 0, count, args, out);
    if (status != FVM_OK || count == 0 || args[0].type != FVM_VALUE_OBJECT)
    {
        return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
    }
    unsigned long id;
    status = fvm_async_post(c, args[0].object, count - 1, count > 1 ? args + 1 : 0, &id);
    if (status == FVM_OK)
    {
        fvm_value_number(out, (double)id);
    }
    return status;
}


/* Script cancellation retains existing numeric coercion/error contracts.
 * It shares IDs with timers but has no legacy SWF-version availability gate. */
FVM_Result fvm_builtin_async_cancel(FVM_Context *c, FVM_Object *, unsigned count,
                                   const FVM_Value *args, FVM_Value *out, void *)
{
    return cancel(c, count, args, out, 0);
}


/* Install an explicit Async namespace, preserving every existing own global.
 * [GC:] Pin the unpublished object across method/global registration. Failure
 * leaves no namespace publication before the final global assignment. Native
 * callbacks have process-local code identity; they are not serialized closures. */
extern "C" FVM_Result fvm_async_install(FVM_Context *c)
{
    if (!fvm_timer_owner(c))
    {
        return FVM_INVALID_ARGUMENT;
    }
    int exists;
    FVM_Result status = fvm_object_has_own(c, c->global, "Async", &exists);
    if (status != FVM_OK || exists)
    {
        return status == FVM_OK ? FVM_INVALID_ARGUMENT : status;
    }
    FVM_Object *space = 0;
    status = fvm_object_create(c, &space);
    if (status != FVM_OK)
    {
        return status;
    }
    status = fvm_gc_pin(c, space);
    if (status != FVM_OK)
    {
        return status;
    }
    status = fvm_object_define_method_rooted(c, space, "post", fvm_builtin_async_post, 0, 0);
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(c, space, "cancel", fvm_builtin_async_cancel, 0, 0);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(c, space, "run", fvm_builtin_async_run, 0, 0);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(c, space, "wrap", fvm_builtin_async_wrap, 0, 0);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(c, space, "block", fvm_builtin_async_block, 0, 0);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(c, space, "_call", fvm_builtin_async_call, 0, 0);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(c, space, "observe", fvm_builtin_async_observe, 0, 0);
    }
    if (status == FVM_OK)
    {
        status = fvm_object_define_method_rooted(c, space, "wait", fvm_builtin_async_wait, 0, 0);
    }
    if (status == FVM_OK)
    {
        FVM_Value value;
        fvm_value_undefined(&value);
        value.type = FVM_VALUE_OBJECT;
        value.object = space;
        status = fvm_set_global(c, "Async", &value);
    }
    fvm_gc_unpin(c, space);
    return status;
}
