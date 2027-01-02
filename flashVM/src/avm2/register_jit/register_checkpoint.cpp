/* Copyright (c) 2026 bhgv
 * [GC:] EN: Return control from native AVM2 slices with fully synchronized frame values.
 * RU: Возвращать управление из машинных порций AVM2 с согласованным кадром.
 */
#include "register_checkpoint.hpp"
#ifdef FVM_AVM2_NATIVE_REGISTER_LOOPS
#include "../debug_frame.hpp"
#include "../../core/worker_context.h"
#include "../../gc/background/interactive.h"
#include "../../jit/mode_internal.hpp"

namespace fvm_avm2
{
namespace
{


/* EN: Detect an armed byte-offset stop in this method's covered instruction range.
 * RU: Найти активную остановку по байтовому смещению в диапазоне этого метода. */
bool has_offset_point(const Invocation &state, size_t first, size_t exit)
{
    const FVM_Context &context = *state.context;
    const FVM_DebugPoints &points = context.execution_mode.breakpoints;
    const FVM_DebugPoints::const_iterator frame = points.find(context.debug_function);
    if (frame == points.end() || frame->second.empty())
    {
        return false;
    }
    const fvm_detail::vector<unsigned long> &offsets = frame->second;
    const unsigned long begin = state.operations[first].offset;
    const unsigned long end = state.operations[exit].offset;
    for (size_t i = 0; i < offsets.size(); ++i)
    {
        if (offsets[i] >= begin && offsets[i] < end)
        {
            return true;
        }
    }
    return false;
}
}


/* EN/RU: See register_checkpoint.hpp. / См. register_checkpoint.hpp. */
const void *register_gc_frame(const Invocation &state, const RegisterLoopHeader &header)
{
    /* [GC:] Number-only fields and invariant string borrows preserve the epoch.
     * Publishing a receiver local changes the rooted frame.
     * RU: Числовые поля и неизменяемые строки сохраняют допуск.
     * Публикация локального получателя меняет удерживаемый кадр. */
    return !header.indexed && !header.calls && !header.math && !header.root_writes ? state.gc_frame() : 0;
}


/* EN/RU: See register_checkpoint.hpp. / См. register_checkpoint.hpp. */
bool register_slice_allowed(const Invocation &state, const RegisterLoopHeader &header, size_t first)
{
    const FVM_Context &context = *state.context;
    const FVM_ExecutionModeState &mode = context.execution_mode;
    if (context.exception_pending || context.fault_pending || mode.breakpoint_busy || mode.replay_depth ||
        mode.breakpoint_step || context.crash.source_step.armed)
    {
        return false;
    }
    if (!fvm_gc_background_slice_allowed(state.context) && !register_gc_frame(state, header))
    {
        return false;
    }
    if (state.diagnostic)
    {
        return !header.returns && !header.calls && (!mode.breakpoint_handler ||
            (!has_offset_point(state, first, header.exit) &&
             !state.diagnostic->has_line_stop(header.first_mark, header.last_mark)));
    }
    return !DebugFrame::enabled(state.context);
}


/* EN/RU: See register_checkpoint.hpp. / См. register_checkpoint.hpp. */
FVM_Result register_slice_checkpoint(Invocation &state, size_t next, const void *frame)
try
{
    FVM_Context *context = state.context;
    state.next = next;
    if (state.returned)
    {
        return fvm_worker_checkpoint(context, context->worker);
    }
    if (state.diagnostic)
    {
        state.diagnostic->locate(state.operations[next]);
    }
    FVM_Result result = context->worker ? fvm_worker_checkpoint(context, context->worker) : FVM_OK;
    if (result == FVM_OK)
    {
        result = fvm_gc_background_activation(context, frame);
    }
    FVM_ExecutionModeState &mode = context->execution_mode;
    if (result == FVM_OK && mode.breakpoint_probe)
    {
        bool pause = false;
        result = mode.breakpoint_probe(mode.breakpoint_probe_data, pause);
        if (result == FVM_OK && pause && mode.breakpoint_handler)
        {
            /* EN: Ordinary dispatch delivers the stop before executing this opcode once.
             * RU: Штатный обработчик доставит остановку перед однократным исполнением команды. */
            result = fvm_debug_step_action(context);
        }
    }
    return result;
}
catch (const std::bad_alloc &)
{
    return FVM_OUT_OF_MEMORY;
}
catch (...)
{
    /* EN: The generated caller has no unwind metadata for host callbacks.
     * RU: Машинный код вызова не содержит данных раскрутки стека для обработчиков хоста. */
    return FVM_ERROR;
}
}
#endif
