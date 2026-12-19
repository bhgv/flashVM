/* Copyright (c) 2026 bhgv
 * EN: Keep redraw requests and the render-event boundary for host event loops.
 * RU: Хранить запросы вывода и обслуживать границу события render для циклов хоста.
 */
#include "../core/runtime.hpp"
#include "../core/execution_work_scope.hpp"
#include "../avm2/stage.hpp"
#include "../avm2/input_events.hpp"
#include "flashvm/stage.h"
#include <new>

namespace
{


/* Prevent lifecycle-phase mutation/observation before touching outputs or context flags. */
bool usable(FVM_Context *c)
{
    return c && !c->destroying && !c->gc_collecting && !c->gc_releasing;
}
}


/* [GC:] EN/RU: See flashvm/stage.h. / См. flashvm/stage.h. */
extern "C" FVM_Result fvm_stage_request_close(FVM_Context *c)
{
    if (!usable(c) || c->script_depth || c->avm2_running || c->swf_advancing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {
        FVM_ExecutionWorkScope work(c);
        return fvm_avm2::window_stage_close(c, work);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Coalesce explicit host requests; unlike updateAfterEvent, the host needs no script-event scope. */
extern "C" FVM_Result fvm_stage_request_update(FVM_Context *c)
{
    if (!usable(c))
    {
        return FVM_INVALID_ARGUMENT;
    }
    c->stage_update_pending = true;
    return FVM_OK;
}


/* Observe a pending request without consuming it or transferring any managed ownership. */
extern "C" FVM_Result fvm_stage_get_update(FVM_Context *c, int *requested)
{
    if (!usable(c) || !requested)
    {
        return FVM_INVALID_ARGUMENT;
    }
    *requested = c->stage_update_pending ? 1 : 0;
    return FVM_OK;
}


/* Consume before drawing so another request made during host presentation remains pending. */
extern "C" FVM_Result fvm_stage_take_update(FVM_Context *c, int *requested)
{
    FVM_Result result = fvm_stage_get_update(c, requested);
    if (result == FVM_OK)
    {
        c->stage_update_pending = false;
    }
    return result;
}


/* [GC:] EN/RU: See flashvm/stage.h. / См. flashvm/stage.h. */
extern "C" FVM_Result fvm_stage_prepare_render(FVM_Context *c)
{
    if (!usable(c) || c->script_depth || c->avm2_running || c->swf_advancing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!c->swf_is_avm2)
    {
        return FVM_OK;
    }
    try
    {
        return fvm_avm2::stage_render_event(c);
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}
