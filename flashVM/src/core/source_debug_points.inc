/* Copyright (c) 2026 bhgv
 * EN: Apply source points and source-stepping policy at rooted AVM1 boundaries.
 * RU: Применять точки и шаг по исходнику на границах AVM1 с удерживаемыми корнями.
 */

/* Update all action starts for one source line. This also handles duplicate SWD records. */
static FVM_Result mark_breakpoint(FVM_Context *c, unsigned long module_id, unsigned long line, int enabled)
{
    if (!c || c->destroying || c->gc_releasing || c->crash.busy || !line || (enabled != 0 && enabled != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_DebugSymbols *symbols = c->crash.symbols;
    if (!symbols)
    {
        return FVM_NOT_FOUND;
    }
    bool found = false;
    for (size_t i = 0; i < symbols->lines.size(); ++i)
    {
        Line &point = symbols->lines[i];
        if (point.module == module_id && point.line == line)
        {
            point.breakpoint_first = enabled && !found;
            found = true;
            if (point.breakpoint != (enabled != 0))
            {
                point.breakpoint = enabled != 0;
                if (enabled)
                {
                    ++symbols->breakpoints;
                }
                else
                {
                    --symbols->breakpoints;
                }
            }
        }
    }
    return found ? FVM_OK : FVM_NOT_FOUND;
}



/* EN/RU: See flashvm/source_debug.h. / См. flashvm/source_debug.h. */
extern "C" FVM_Result fvm_debug_set_source_breakpoint(FVM_Context *c, unsigned long module_id,
    unsigned long line, int enabled)
{
    const FVM_Result status = mark_breakpoint(c, module_id, line, enabled);
    if (status == FVM_OK)
    {
        c->crash.symbols->conditions.erase(FVM_DebugSymbols::Coordinate(module_id, line));
    }
    return status;
}


/* EN/RU: See flashvm/source_debug.h. / См. flashvm/source_debug.h. */
extern "C" FVM_Result fvm_debug_set_source_condition(FVM_Context *c, unsigned long module_id,
    unsigned long line, const char *expression, size_t size)
{
    if (!size)
    {
        return fvm_debug_set_source_breakpoint(c, module_id, line, 1);
    }
    if (!c || c->destroying || c->gc_releasing || c->crash.busy || !line)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_DebugSymbols *symbols = c->crash.symbols;
    if (!symbols)
    {
        return FVM_NOT_FOUND;
    }
    FVM_DebugCondition condition;
    const FVM_Result parsed = fvm_debug_compile_condition(expression, size, condition);
    if (parsed != FVM_OK)
    {
        return parsed;
    }
    const FVM_DebugSymbols::Coordinate coordinate(module_id, line);
    try
    {
        FVM_DebugCondition &stored = symbols->conditions[coordinate];
        const FVM_Result status = mark_breakpoint(c, module_id, line, 1);
        if (status != FVM_OK)
        {
            symbols->conditions.erase(coordinate);
            return status;
        }
        stored.nodes.swap(condition.nodes);
        stored.text.swap(condition.text);
        stored.at_return = condition.at_return;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* Copy one row per enabled source point, regardless of the number of action offsets. */
extern "C" int fvm_debug_visit_source_points(const FVM_Context *c, FVM_SourcePointVisitor visit, void *state)
{
    const FVM_DebugSymbols *symbols = c->crash.symbols;
    if (symbols && symbols->breakpoints)
    {
        for (size_t i = 0; i < symbols->lines.size(); ++i)
        {
            const Line &line = symbols->lines[i];
            if (line.breakpoint_first)
            {
                const Module *source = module(*symbols, line.module);
                const std::map<FVM_DebugSymbols::Coordinate, FVM_DebugCondition>::const_iterator condition =
                    symbols->conditions.find(FVM_DebugSymbols::Coordinate(line.module, line.line));
                const char *expression = condition == symbols->conditions.end() ? 0 : condition->second.text.c_str();
                if (!visit(state, source->name.c_str(), line.line, source->basename_unique, expression))
                {
                    return 0;
                }
            }
        }
    }
    return 1;
}


/* Arm a source step without retaining any local values or switching engines. */
extern "C" FVM_Result fvm_debug_step_source(FVM_Context *c, int step_over)
{
    if (!c || c->destroying || !c->execution_mode.breakpoint_busy || (step_over != 0 && step_over != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_DebugSymbols *symbols = c->crash.symbols;
    if (!symbols || symbols->lines.empty())
    {
        return FVM_NOT_FOUND;
    }
    const Line *line = live_line(*symbols, c->crash.active, c->debug_offset);
    LineStep &step = symbols->step;
    step.frame = line ? c->crash.active : 0;
    step.module = line ? line->module : 0;
    step.line = line ? line->line : 0;
    step.depth = step_over ? c->script_depth : std::numeric_limits<unsigned int>::max();
    step.armed = true;
    c->execution_mode.breakpoint_step = false;
    return FVM_OK;
}


/* Query mapped stops only when source breakpoints or stepping are active. */
bool fvm_debug_source_stop(FVM_Context *c, const FVM_Value *returned)
{
    FVM_DebugSymbols *symbols = c->crash.symbols;
    if (!symbols)
    {
        return false;
    }
    const LineStep &step = symbols->step;
    bool may_step = step.armed && c->script_depth <= step.depth;
    if (!symbols->breakpoints && !may_step)
    {
        return false;
    }
    FVM_CrashActivation *frame = c->crash.active;
    const Line *line = live_line(*symbols, frame, c->debug_offset);
    if (!line)
    {
        return false;
    }
    if (may_step && (step.frame != frame || step.module != line->module || step.line != line->line))
    {
        return true;
    }
    if (!line->breakpoint)
    {
        return false;
    }
    const bool exact = line->offset == frame->source_origin + c->debug_offset;
    const std::map<FVM_DebugSymbols::Coordinate, FVM_DebugCondition>::const_iterator condition =
        symbols->conditions.find(FVM_DebugSymbols::Coordinate(line->module, line->line));
    if (condition == symbols->conditions.end())
    {
        return exact;
    }
    return (exact || (returned && condition->second.at_return)) &&
        fvm_debug_condition_matches(c, condition->second, returned);
}


/* Cancel any pending source step at a new stop or before using another step mode. */
void fvm_debug_source_step_clear(FVM_Context *c)
{
    if (c->crash.symbols)
    {
        c->crash.symbols->step = LineStep();
    }
}


/* The next mapped caller or timeline action becomes eligible once the origin returns. */
void fvm_debug_source_frame_finished(FVM_Context *c, const FVM_CrashActivation *frame)
{
    LineStep &step = c->crash.symbols->step;
    if (step.frame == frame)
    {
        step.frame = 0;
    }
}
