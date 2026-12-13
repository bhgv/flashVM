/* Copyright (c) 2026 bhgv
 * EN: Dispatch synchronous debugger stops from the shared rooted action checkpoint.
 * RU: Останавливать выполнение у общего диспетчера действий с удерживаемыми корнями.
 */
#include "mode_internal.hpp"
#include "../core/crash_internal.hpp"
#include "../core/source_debug_view.h"
#include <limits>


/* EN: Report whether the named body has any exact offsets registered.
 * RU: Сообщить, есть ли зарегистрированные смещения для заданного тела. */
bool fvm_debug_has_breakpoints(FVM_Context *c, const fvm_detail::string &name)
{
    return c->execution_mode.breakpoints.find(name) != c->execution_mode.breakpoints.end();
}


/* EN: Change a point on the owning thread without replacing native code.
 * RU: Изменить точку в потоке-владельце без замены машинного кода. */
static FVM_Result set_point(FVM_DebugPoints &points, const char *label, unsigned long offset, int enabled)
{
    if (!label || (enabled != 0 && enabled != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    try
    {


        fvm_detail::string name(label);
        FVM_DebugPoints::iterator found = points.find(name);
        if (found != points.end())
        {
            fvm_detail::vector<unsigned long> &offsets = found->second;
            for (size_t i = 0; i < offsets.size(); ++i)
            {
                if (offsets[i] == offset)
                {
                    if (!enabled)
                    {
                        offsets[i] = offsets.back();
                        offsets.pop_back();
                        if (offsets.empty())
                        {
                            points.erase(found->first);
                        }
                    }
                    return FVM_OK;
                }
            }
            if (enabled)
            {
                offsets.push_back(offset);
            }
        }
        else if (enabled)
        { /* Construct off-map: allocation failure cannot leave an empty exclusion behind. */
            fvm_detail::vector<unsigned long> offsets;
            offsets.push_back(offset);
            points[name].swap(offsets);
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See flashvm/debug.h. / См. flashvm/debug.h. */
extern "C" FVM_Result fvm_debug_set_breakpoint(FVM_Context *c, const char *function, unsigned long offset, int enabled)
{
    return c && !c->destroying && !c->gc_releasing ?
        set_point(c->execution_mode.breakpoints, function, offset, enabled) : FVM_INVALID_ARGUMENT;
}


/* EN/RU: See flashvm/source_debug.h. / См. flashvm/source_debug.h. */
extern "C" FVM_Result fvm_debug_set_abc_source_breakpoint(FVM_Context *c, const char *path, unsigned long line, int enabled)
{
    return c && !c->destroying && !c->gc_releasing && path && *path && line ?
        set_point(c->execution_mode.abc_source_points, path, line, enabled) : FVM_INVALID_ARGUMENT;
}


/* The embedding application owns callback state until replacement or context destruction. */
extern "C" FVM_Result
fvm_debug_set_breakpoint_handler(FVM_Context *c, FVM_DebugBreakpointHandler callback, void *userdata)
{
    if (!c || c->destroying || c->gc_releasing)
    {
        return FVM_INVALID_ARGUMENT;
    }
    c->execution_mode.breakpoint_handler = callback;
    c->execution_mode.breakpoint_data = userdata;
    c->execution_mode.breakpoint_probe = 0;
    c->execution_mode.breakpoint_probe_data = 0;
    c->execution_mode.breakpoint_step = false;
    fvm_debug_source_step_clear(c);
    return FVM_OK;
}


/* EN/RU: See mode_internal.hpp. / См. mode_internal.hpp. */
void fvm_debug_set_checkpoint_probe(FVM_Context *context, FVM_DebugCheckpointProbe probe, void *data)
{
    context->execution_mode.breakpoint_probe = probe;
    context->execution_mode.breakpoint_probe_data = data;
}


/* EN/RU: See flashvm/debug.h. / См. flashvm/debug.h. */
extern "C" FVM_Result fvm_debug_step_action(FVM_Context *context)
{
    if (!context || context->destroying || !context->execution_mode.breakpoint_handler)
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->execution_mode.breakpoint_step = true;
    context->execution_mode.breakpoint_depth = std::numeric_limits<unsigned int>::max();
    fvm_debug_source_step_clear(context);
    return FVM_OK;
}


/* EN/RU: See flashvm/debug.h. / См. flashvm/debug.h. */
extern "C" FVM_Result fvm_debug_next_action(FVM_Context *context)
{
    if (!context || !context->execution_mode.breakpoint_busy)
    {
        return FVM_INVALID_ARGUMENT;
    }
    context->execution_mode.breakpoint_step = true;
    context->execution_mode.breakpoint_depth = context->script_depth;
    fvm_debug_source_step_clear(context);
    return FVM_OK;
}


/* EN/RU: See source_debug_view.h. / См. source_debug_view.h. */
FVM_Result fvm_debug_finish_action(FVM_Context *context)
{
    if (!context || context->destroying || !context->execution_mode.breakpoint_busy)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (!context->script_depth || !context->crash.active || !context->crash.active->previous)
    {
        return FVM_NOT_FOUND;
    }
    context->execution_mode.breakpoint_step = true;
    context->execution_mode.breakpoint_depth = context->script_depth - 1;
    fvm_debug_source_step_clear(context);
    return FVM_OK;
}


/* EN/RU: See source_debug_view.h. / См. source_debug_view.h. */
void fvm_debug_cancel_step(FVM_Context *context)
{
    context->execution_mode.breakpoint_step = false;
    fvm_debug_source_step_clear(context);
}


/* EN: Match an explicit body/offset pair without changing the registered set.
 * RU: Сопоставить явную пару имя/смещение без изменения набора точек. */
static bool matching_point(const FVM_DebugPoints &points, const fvm_detail::string &name, unsigned long offset)
{
    FVM_DebugPoints::const_iterator found = points.find(name);
    if (found != points.end())
    {
        const fvm_detail::vector<unsigned long> &offsets = found->second;
        for (size_t i = 0; i < offsets.size(); ++i)
        {
            if (offsets[i] == offset)
            {
                return true;
            }
        }
    }
    return false;
}


/* EN: Enter the owner callback before an action with rooted interpreter or native storage.
 * RU: Войти в колбэк владельца перед действием с корнями интерпретатора или JIT. */
FVM_Result fvm_debug_breakpoint_poll(FVM_Context *c, const FVM_Value *returned)
{
    FVM_ExecutionModeState &state = c->execution_mode;
    if ((!state.breakpoint_handler && !state.breakpoint_probe) || state.breakpoint_busy || state.replay_depth)
    {
        return FVM_OK;
    }
    bool pause = false;
    if (state.breakpoint_probe)
    {
        const FVM_Result checked = state.breakpoint_probe(state.breakpoint_probe_data, pause);
        if (checked != FVM_OK)
        {
            return checked;
        }
    }
    if (!state.breakpoint_handler)
    {
        return FVM_OK;
    }
    bool stepping = pause || (state.breakpoint_step && c->script_depth <= state.breakpoint_depth);
    const bool abc_point = c->crash.active && c->crash.active->source_mark &&
        matching_point(state.abc_source_points, c->debug_source, c->debug_line);
    if (!stepping && !abc_point && !matching_point(state.breakpoints, c->debug_function, c->debug_offset) &&
        !fvm_debug_source_stop(c, returned))
    {
        return FVM_OK;
    }
    state.breakpoint_step = false;
    fvm_debug_source_step_clear(c);
    FVM_DebugBreakpoint location;
    location.function = c->debug_function.c_str();
    location.source = c->debug_source.c_str();
    location.offset = c->debug_offset;
    location.line = c->debug_line;
    /* Fetch source text only on a stop. The line matcher uses offset records alone. */
    FVM_DebugSourcePosition source;
    if (fvm_debug_current_source(c, &source) == FVM_OK)
    {
        if (source.module_id)
        {
            location.source = source.source;
        }
        location.line = source.line;
    }
    state.breakpoint_busy = true;
    state.breakpoint_return = returned;
    FVM_Result result;
    try
    {
        result = state.breakpoint_handler(c, &location, state.breakpoint_data);
    }
    catch (const std::bad_alloc &)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    catch (...)
    {
        result = FVM_ERROR;
    }
    state.breakpoint_return = 0;
    state.breakpoint_busy = false;
    if (result != FVM_OK)
    {
        state.breakpoint_step = false;
        fvm_debug_source_step_clear(c);
    }
    return result;
}
