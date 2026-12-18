/* Copyright (c) 2026 bhgv
 * EN: Dispatch synchronous debugger stops from the shared rooted action checkpoint.
 * RU: Останавливать выполнение у общего диспетчера действий с удерживаемыми корнями.
 */
#include "mode_internal.hpp"
#include "abc_debug_points.hpp"
#include "../core/crash_internal.hpp"
#include "../core/source_debug_view.h"
#include "flashvm/source_debug.h"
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


/* EN: Install, replace or erase an ABC point after validating the complete condition.
 * Path is copied. A parse or allocation failure leaves any previous point intact.
 * RU: Установить, заменить либо удалить точку ABC после проверки всего условия.
 * Путь копируется. Ошибка разбора или выделения оставляет прежнюю точку. */
FVM_Result fvm_debug_abc_points_put(FVM_Context *c, FVM_AbcDebugPoints &points,
    const char *path, unsigned long line, int enabled, const char *expression, size_t size)
{
    if (!c || c->destroying || c->gc_releasing || c->crash.busy || !path || !*path || !line ||
        (enabled != 0 && enabled != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_DebugCondition condition;
    if (size)
    {
        const FVM_Result parsed = fvm_debug_compile_condition(expression, size, condition);
        if (parsed != FVM_OK)
        {
            return parsed;
        }
    }
    try
    {
        const fvm_detail::string name(path);
        const FVM_AbcDebugPoints::iterator found = points.find(name);
        if (enabled)
        {
            FVM_AbcDebugLines lines;
            FVM_DebugCondition &stored = (found == points.end() ? lines : found->second)[line];
            stored.nodes.swap(condition.nodes);
            stored.text.swap(condition.text);
            stored.at_return = condition.at_return;
            if (found == points.end())
            {
                points[name].swap(lines);
            }
        }
        else if (found != points.end())
        {
            found->second.erase(line);
            if (found->second.empty())
            {
                points.erase(name);
            }
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See flashvm/source_debug.h. / См. flashvm/source_debug.h. */
extern "C" FVM_Result fvm_debug_set_abc_source_breakpoint(FVM_Context *c, const char *path, unsigned long line, int enabled)
{
    return c ? fvm_debug_abc_points_put(c, c->execution_mode.abc_source_points, path, line, enabled, 0, 0) :
        FVM_INVALID_ARGUMENT;
}


/* EN/RU: See flashvm/source_debug.h. / См. flashvm/source_debug.h. */
extern "C" FVM_Result fvm_debug_set_abc_source_condition(FVM_Context *c, const char *path,
    unsigned long line, const char *expression, size_t size)
{
    return c ? fvm_debug_abc_points_put(c, c->execution_mode.abc_source_points, path, line, 1, expression, size) :
        FVM_INVALID_ARGUMENT;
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


/* EN: Evaluate a mapped ABC line or return point against rooted data.
 * A line condition is evaluated only at its source mark. Return conditions
 * are evaluated only with the actual result, while its source line is active.
 * RU: Проверить точку строки или возврата ABC по удерживаемым данным.
 * Условие строки проверяется только у метки. Условие возврата проверяется
 * только с фактическим результатом на активной строке исходника. */
static bool matching_abc_point(FVM_Context *c, const FVM_Value *returned)
{
    const FVM_CrashActivation *frame = c->crash.active;
    if (!frame || !frame->embedded_source || (!returned && !frame->source_mark))
    {
        return false;
    }
    const FVM_AbcDebugPoints &points = c->execution_mode.abc_source_points;
    const FVM_AbcDebugPoints::const_iterator file = points.find(c->debug_source);
    if (file == points.end())
    {
        return false;
    }
    const FVM_AbcDebugLines::const_iterator line = file->second.find(c->debug_line);
    if (line == file->second.end() || line->second.at_return != (returned != 0))
    {
        return false;
    }
    const FVM_DebugCondition &condition = line->second;
    return condition.nodes.empty() || fvm_debug_condition_matches(c, condition, returned);
}


/* EN: Dispatch ordinary stops or an ABC return-only point with rooted data.
 * RU: Вызвать обычную точку либо точку возврата ABC с удерживаемыми данными. */
FVM_Result fvm_debug_breakpoint_poll(FVM_Context *c, const FVM_Value *returned)
{
    FVM_ExecutionModeState &state = c->execution_mode;
    if ((!state.breakpoint_handler && !state.breakpoint_probe) || state.breakpoint_busy || state.replay_depth)
    {
        return FVM_OK;
    }
    const bool abc_return = returned && c->crash.active && c->crash.active->embedded_source;
    bool pause = false;
    if (!abc_return && state.breakpoint_probe)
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
    const bool stepping = pause || (state.breakpoint_step && c->script_depth <= state.breakpoint_depth);
    const bool stop = abc_return ? matching_abc_point(c, returned) :
        stepping || matching_abc_point(c, returned) ||
        matching_point(state.breakpoints, c->debug_function, c->debug_offset) || fvm_debug_source_stop(c, returned);
    if (!stop)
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
