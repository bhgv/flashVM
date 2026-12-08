/* Copyright (c) 2026 bhgv
 * EN: Apply source points and source-stepping policy at rooted AVM1 boundaries.
 * RU: Применять точки и шаг по исходнику на границах AVM1 с удерживаемыми корнями.
 */

/* EN: Hold the native point table without retaining values from any VM.
 * RU: Удержать нативную таблицу точек без ссылок на значения VM. */
class SourcePointLock
{
    FVM_PortSync *lock_; /* Borrowed from a retained source image. */
    SourcePointLock(const SourcePointLock &);
    SourcePointLock &operator=(const SourcePointLock &);

public:
    explicit SourcePointLock(FVM_PortSync *lock) : lock_(lock) { fvm_port_sync_lock(lock_); }
    ~SourcePointLock() { fvm_port_sync_unlock(lock_); }
};


/* EN: Change a mapped point and publish its complete parsed condition atomically.
 * RU: Изменить точку на карте и целиком опубликовать разобранное условие. */
static FVM_Result put_source_point(FVM_Context *context, unsigned long unit, unsigned long line,
                                    int enabled, const char *expression, size_t size)
{
    if (!context || context->destroying || context->gc_releasing || context->crash.busy ||
        !line || (enabled != 0 && enabled != 1))
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_DebugSymbols *symbols = context->crash.symbols;
    if (!symbols)
    {
        return FVM_NOT_FOUND;
    }
    FVM_DebugSourceData &data = symbols->data;
    size_t index = 0;
    while (index < data.lines.size() &&
           (data.lines[index].module != unit || data.lines[index].line != line))
    {
        ++index;
    }
    if (index == data.lines.size())
    {
        return FVM_NOT_FOUND;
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
    const FVM_DebugSourceData::Coordinate coordinate(unit, line);
    SourcePointLock lock(data.points_lock);
    try
    {
        if (enabled)
        {
            FVM_DebugCondition &stored = data.points[coordinate];
            stored.nodes.swap(condition.nodes);
            stored.text.swap(condition.text);
            stored.at_return = condition.at_return;
        }
        else
        {
            data.points.erase(coordinate);
        }
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        return FVM_OUT_OF_MEMORY;
    }
}


/* EN/RU: See flashvm/source_debug.h. / См. flashvm/source_debug.h. */
extern "C" FVM_Result fvm_debug_set_source_breakpoint(FVM_Context *context, unsigned long unit,
                                                     unsigned long line, int enabled)
{
    return put_source_point(context, unit, line, enabled, 0, 0);
}


/* EN/RU: See flashvm/source_debug.h. / См. flashvm/source_debug.h. */
extern "C" FVM_Result fvm_debug_set_source_condition(FVM_Context *context, unsigned long unit,
    unsigned long line, const char *expression, size_t size)
{
    return put_source_point(context, unit, line, 1, expression, size);
}


/* EN/RU: See source_debug_view.h. / См. source_debug_view.h. */
extern "C" int fvm_debug_visit_source_points(const FVM_Context *context, FVM_SourcePointVisitor visit, void *state)
{
    if (context->crash.symbols)
    {
        const FVM_DebugSourceData &data = context->crash.symbols->data;
        SourcePointLock lock(data.points_lock);
        for (FVM_DebugSourceData::Points::const_iterator point = data.points.begin();
             point != data.points.end(); ++point)
        {
            const Module *source = module(data, point->first.first);
            const char *expression = point->second.nodes.empty() ? 0 : point->second.text.c_str();
            if (!visit(state, source->name.c_str(), point->first.second, source->basename_unique, expression))
            {
                return 0;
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
    if (!symbols || symbols->data.lines.empty())
    {
        return FVM_NOT_FOUND;
    }
    const Line *line = live_line(symbols->data, c->crash.active, c->debug_offset);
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
    const FVM_DebugSourceData &data = symbols->data;
    SourcePointLock lock(data.points_lock);
    if (data.points.empty() && !may_step)
    {
        return false;
    }
    FVM_CrashActivation *frame = c->crash.active;
    const Line *line = live_line(data, frame, c->debug_offset);
    if (!line)
    {
        return false;
    }
    if (may_step && (step.frame != frame || step.module != line->module || step.line != line->line))
    {
        return true;
    }
    const FVM_DebugSourceData::Points::const_iterator point =
        data.points.find(FVM_DebugSourceData::Coordinate(line->module, line->line));
    if (point == data.points.end())
    {
        return false;
    }
    const bool exact = line->offset == frame->source_origin + c->debug_offset;
    const FVM_DebugCondition &condition = point->second;
    if (condition.nodes.empty())
    {
        return exact;
    }
    return (exact || (returned && condition.at_return)) && fvm_debug_condition_matches(c, condition, returned);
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
