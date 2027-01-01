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
    const SourceUnits &units = symbols->set.units;
    const SourceUnits::const_iterator target = units.find(unit);
    if (target == units.end())
    {
        return FVM_NOT_FOUND;
    }
    FVM_DebugSourceData &data = *target->second.data;
    const unsigned long module_id = target->second.script->id;
    size_t index = 0;
    while (index < data.lines.size() &&
           (data.lines[index].module != module_id || data.lines[index].line != line))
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
    const FVM_DebugSourceData::Coordinate coordinate(module_id, line);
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
        const FVM_DebugSourceSet &set = context->crash.symbols->set;
        for (size_t i = 0; i < set.images.size(); ++i)
        {
            const FVM_DebugSourceData &data = *set.images[i];
            SourcePointLock lock(data.points_lock);
            for (FVM_DebugSourceData::Points::const_iterator point = data.points.begin();
                 point != data.points.end(); ++point)
            {
                const Module *source = module(data, point->first.first);
                const SourceUnit &unit = set.units.find(source->unit)->second;
                const char *expression = point->second.nodes.empty() ? 0 : point->second.text.c_str();
                if (!visit(state, source_label(*source).c_str(), point->first.second, unit.basename_unique, expression))
                {
                    return 0;
                }
            }
        }
    }
    const FVM_AbcDebugPoints &abc = context->execution_mode.abc_source_points;
    for (FVM_AbcDebugPoints::const_iterator file = abc.begin(); file != abc.end(); ++file)
    {
        for (FVM_AbcDebugLines::const_iterator point = file->second.begin(); point != file->second.end(); ++point)
        {
            const char *expression = point->second.nodes.empty() ? 0 : point->second.text.c_str();
            if (!visit(state, file->first.c_str(), point->first, 0, expression))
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
    const bool embedded = c->crash.active && c->crash.active->embedded_source;
    const FVM_DebugSymbols *symbols = c->crash.symbols;
    if (!embedded)
    {
        size_t i = 0;
        while (symbols && i < symbols->set.images.size() && symbols->set.images[i]->lines.empty())
        {
            ++i;
        }
        if (!symbols || i == symbols->set.images.size())
        {
            return FVM_NOT_FOUND;
        }
    }
    FVM_DebugSourcePosition position = {};
    FVM_SourceStep &step = c->crash.source_step;
    step.frame = fvm_debug_current_source(c, &position) == FVM_OK ? c->crash.active : 0;
    step.module = position.module_id;
    step.line = position.line;
    step.path = position.source;
    step.path_size = position.source_size;
    step.depth = step_over ? c->script_depth : std::numeric_limits<unsigned int>::max();
    step.armed = true;
    c->execution_mode.breakpoint_step = false;
    return FVM_OK;
}


/* EN: Check whether an uncataloged activation needs a copied-code lookup.
 * RU: Проверить, нужен ли поиск по копии байткода кадра без известного образа. */
static bool has_source_points(const FVM_DebugSourceSet &set)
{
    for (size_t i = 0; i < set.images.size(); ++i)
    {
        const FVM_DebugSourceData &data = *set.images[i];
        SourcePointLock lock(data.points_lock);
        if (!data.points.empty())
        {
            return true;
        }
    }
    return false;
}


/* Query mapped stops only when source breakpoints or stepping are active. */
bool fvm_debug_source_stop(FVM_Context *c, const FVM_Value *returned)
{
    FVM_DebugSymbols *symbols = c->crash.symbols;
    FVM_CrashActivation *frame = c->crash.active;
    if (!frame || frame->external)
    {
        return false;
    }
    const FVM_SourceStep &step = c->crash.source_step;
    const bool may_step = step.armed && c->script_depth <= step.depth;
    if (frame->embedded_source)
    {
        FVM_DebugSourcePosition position;
        /* EN: A jump can land on a compiler-generated edge after a skipped
         * return. Its inherited line describes the preceding code. Only an
         * executed debugline starts a new line in the same frame. A return
         * may still stop in the caller at the original call site.
         * RU: Переход может попасть на служебное ребро за пропущенным return.
         * Унаследованная строка относится к предыдущему коду. В том же кадре
         * нужна исполненная debugline. При возврате можно остановиться на
         * строке вызова в родительском кадре. */
        return may_step && (frame != step.frame || frame->source_mark) &&
            fvm_debug_current_source(c, &position) == FVM_OK &&
            (frame != step.frame || position.line != step.line || position.source_size != step.path_size ||
                (position.source != step.path && memcmp(position.source, step.path, position.source_size)));
    }
    if (!symbols || frame->source_origin == FVM_SWD_ORIGIN_MISSING)
    {
        return false;
    }
    const FVM_DebugSourceData *image = frame->source_image;
    if (!image)
    {
        const FVM_DebugOrigin *hint = frame_origin(*frame);
        if (hint)
        {
            image = bound_image(*symbols, hint->image);
            if (!image)
            {
                return false;
            }
        }
        else if (!may_step && !has_source_points(symbols->set))
        {
            return false;
        }
    }
    if (image && !may_step)
    {
        SourcePointLock lock(image->points_lock);
        if (image->points.empty())
        {
            return false;
        }
    }
    const Line *line = live_line(*symbols, frame, c->debug_offset);
    if (!line)
    {
        return false;
    }
    const FVM_DebugSourceData &data = *frame->source_image;
    if (may_step && (step.frame != frame || step.module != module(data, line->module)->unit || step.line != line->line))
    {
        return true;
    }
    SourcePointLock lock(data.points_lock);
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
    c->crash.source_step = FVM_SourceStep();
}


/* The next mapped caller or timeline action becomes eligible once the origin returns. */
void fvm_debug_source_frame_finished(FVM_Context *c, const FVM_CrashActivation *frame)
{
    FVM_SourceStep &step = c->crash.source_step;
    if (step.frame == frame)
    {
        step.frame = 0;
        step.path = 0;
        step.path_size = 0;
    }
}
