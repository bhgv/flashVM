/* Copyright (c) 2026 bhgv
 * [GC:] EN: Capture bounded heap slices and commit returned GC work at safe points.
 * RU: Копирование порций кучи и принятие результатов GC в безопасных точках.
 */
#include "state.hpp"
#include "interactive.h"
#include "workers.hpp"
#include "../common/edges.hpp"
#include "../mark_sweep/collect.hpp"
#include "../../core/runtime.hpp"
#include "../../../ports/monotonic_port.h"
#include "flashvm/gc.h"
#include <limits.h>


/* [GC:] EN: Record time only for a turn that actually does GC work.
 * RU: Измерять только те проходы, в которых выполняется работа GC. */
class OwnerTimer
{
    FVM_GCPhaseTime &phase_; /* The owner-local destination for this sample. */
    double start_;         /* Monotonic timestamp, negative if unavailable. */

public:
    /* [GC:] EN: Begin timing real work. / RU: Начать замер работы. */
    explicit OwnerTimer(FVM_GCPhaseTime &phase) : phase_(phase), start_(-1)
    {
        fvm_port_monotonic_ms(&start_);
    }


    /* [GC:] EN: Add a valid sample. / RU: Добавить корректный замер. */
    ~OwnerTimer()
    {
        double end;
        if (start_ >= 0 && fvm_port_monotonic_ms(&end) && end >= start_)
        {
            double elapsed = end - start_;
            phase_.total_ms += elapsed;
            if (elapsed > phase_.max_ms)
            {
                phase_.max_ms = elapsed;
            }
        }
    }
};


/* [GC:] EN: Adapt one owner traversal to a copied root or adjacency vector.
 * RU: Передать результаты обхода владельцем в копию списка корней или рёбер. */
struct CopyEdges
{
    const FVM_Context *context;          /* Borrowed only while the owner copies. */
    const size_t limit;                  /* Stable prefix in this snapshot. */
    fvm_detail::vector<size_t> *output;  /* Destination of copied slot indices. */
};


/* [GC:] EN: Copy object's slot if it belongs to the captured prefix. Later
 * objects are kept and their current edges checked at publication.
 * RU: Скопировать номер object из префикса. Более новые объекты сохраняются,
 * а их ссылки проверяются при принятии результата. */
static void copy_slot(void *state, FVM_Object *object)
{
    const CopyEdges &copy = *static_cast<const CopyEdges *>(state);
    if (object && object->owner == copy.context && object->gc_slot < copy.limit)
    {
        copy.output->push_back(object->gc_slot);
    }
}


/* [GC:] EN: Copy at most one slice of stable string descriptors per object
 * slice. Later appends stay in the owner tail. Any rollback cancels the draft.
 * RU: За одну порцию объектов скопировать не больше одной порции описаний
 * строк. Остаток обработает владелец. Откат отменяет снимок. */
static void copy_ranges(const FVM_Context &context, FVM_GCGraph &graph)
{
    FVM_StringGCRanges &ranges = graph.ranges;
    if (ranges.size() == graph.string_count)
    {
        return;
    }
    const size_t origin = reinterpret_cast<size_t>(context.strings[0].data);
    const size_t count = graph.string_count;
    size_t left = FVM_GC_CAPTURE_ENTRY_LIMIT;
    for (size_t i = ranges.size(); i < count && left; ++i, --left)
    {
        const FVM_ContextString &item = context.strings[i];
        const FVM_StringGCRange range = {reinterpret_cast<size_t>(item.data) - origin, item.length, i};
        ranges.push_back(range);
    }
}


/* [GC:] EN: Extend the owner-local draft. Set more when another safe point
 * can advance it. The last slice also publishes copied activation roots.
 * RU: Дополнить черновик владельца. Установить more, когда нужна следующая
 * безопасная точка. Последняя порция копирует и корни вызовов. */
static void copy_slice(FVM_Context *context, FVM_GCGraph &graph, int *more)
{
    copy_ranges(*context, graph);
    CopyEdges copy = {context, graph.count, &graph.edges};
    const FVM_GCVisitor visitor = {&copy, copy_slot, 0};
    const size_t first = graph.ends.size();
    const size_t left = graph.count - first;
    const size_t end = first + (left < FVM_GC_CAPTURE_ROW_LIMIT ? left : FVM_GC_CAPTURE_ROW_LIMIT);
    size_t entries_left = FVM_GC_CAPTURE_ENTRY_LIMIT;
    for (size_t i = first; i < end; ++i)
    {
        FVM_Object *object = context->objects[i];
        const size_t entries = fvm_gc_edge_entries(object);
        if (entries > FVM_GC_CAPTURE_ENTRY_LIMIT)
        {
            /* [GC:] Missing edges can only add candidates. The owner checks all
             * retained objects again before detaching anything.
             * RU: Пропущенные ссылки лишь добавляют кандидатов. Перед отсоединением
             * владелец заново проверит все сохранённые объекты. */
            ++context->gc_background.stats.omitted_rows;
        }
        else
        {
            if (entries > entries_left)
            {
                break;
            }
            entries_left -= entries;
            fvm_gc_visit_edges(object, visitor);
        }
        graph.ends.push_back(graph.edges.size());
        if (object->gc_pins)
        {
            graph.roots.push_back(i);
        }
    }
    if (graph.ends.size() == graph.count && graph.ranges.size() == graph.string_count)
    {
        copy.output = &graph.roots;
        fvm_gc_visit_roots(context, visitor);
    }
    else if (more)
    {
        *more = 1;
    }
}


/* [GC:] EN: Revalidate a completed graph at a safe point. Transfer detached
 * storage to the retirement lane. context and graph belong to this caller.
 * RU: Перепроверить готовый граф в безопасной точке. Передать отсоединённую
 * память очереди освобождения. context и graph принадлежат вызывающему. */
static FVM_Result commit(FVM_Context *context, FVM_GCGraph *graph)
{
    FVM_GCBackground &background = context->gc_background;
    if (graph->result != FVM_OK)
    {
        delete graph;
        return fvm_gc_collect(context, 0);
    }
    FVM_GCRetirement *batch = new (std::nothrow) FVM_GCRetirement;
    if (!batch)
    {
        delete graph;
        return fvm_gc_collect(context, 0);
    }
    FVM_Result result = fvm_gc_run(context, graph, batch, 0);
    delete graph;
    if (!batch->objects.empty() || !batch->strings.empty())
    {
        fvm_gc_workers_retire(background.workers, batch);
    }
    else
    {
        delete batch;
    }
    return result;
}


/* [GC:] EN: Compute the current background threshold for a non-suspended context.
 * RU: Вычислить текущий порог фоновой сборки для неприостановленного контекста. */
static unsigned long allocation_threshold(FVM_Context *context)
{
    unsigned long threshold = 0;
    fvm_gc_threshold(context, &threshold);
    const unsigned long maximum = threshold * 16; /* Bound additional allocation debt. */
    const size_t objects = context->objects.size() / 2;
    const size_t strings = context->gc_strings_traced ? context->strings.size() / 2 : 0;
    const size_t growth = objects + strings;
    if (growth > threshold)
    {
        threshold = growth < maximum ? static_cast<unsigned long>(growth) : maximum;
    }
    return threshold;
}


/* [GC:] EN: Amortize full-heap capture and validation over allocations.
 * RU: Распределить цену копирования и проверки кучи по новым выделениям. */
static bool due(FVM_Context *context)
{
    return context->gc_mode != FVM_GC_SUSPENDED &&
        context->gc_allocations >= allocation_threshold(context);
}


/* [GC:] EN/RU: See flashvm/gc.h. / См. flashvm/gc.h. */
extern "C" FVM_Result fvm_gc_collect_if_imminent(FVM_Context *context, double imminence,
    int *collected, unsigned long *reclaimed)
{
    if (!context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (imminence != imminence)
    {
        imminence = 0.75;
    }
    else if (imminence < 0)
    {
        imminence = 0.25;
    }
    else if (imminence > 1)
    {
        imminence = 1;
    }
    unsigned long freed = 0;
    int performed = 0;
    if (!context->destroying && !context->gc_collecting && !context->gc_releasing &&
        !context->gc_native_depth && context->gc_mode != FVM_GC_SUSPENDED)
    {
        const double ratio = static_cast<double>(context->gc_allocations) / allocation_threshold(context);
        const double pressure = ratio < 1 ? ratio : 1;
        if (pressure > imminence)
        {
            const FVM_Result result = fvm_gc_collect(context, &freed);
            if (result != FVM_OK)
            {
                return result;
            }
            performed = 1;
        }
    }
    if (collected)
    {
        *collected = performed;
    }
    if (reclaimed)
    {
        *reclaimed = freed;
    }
    return FVM_OK;
}


/* [GC:] EN/RU: See background.h. / См. background.h. */
extern "C" int fvm_gc_background_idle(FVM_Context *context)
{
    return !context->gc_background.graph && !due(context);
}


/* [GC:] EN: Leave an event-driven owner one additional allocation budget
 * from the start of capture. Saturation and unhosted scripts must progress
 * even if they never return to a host. Only read owner-local state.
 * RU: Дать оконному скрипту ещё один бюджет выделений с начала копирования.
 * При насыщении счётчика и без сигнала сборка продвигается даже без возврата
 * к хосту. Читать только состояние владельца. */
static bool can_defer(FVM_Context *context)
{
    const FVM_GCBackground &background = context->gc_background;
    if (!background.wake || context->gc_allocations == ULONG_MAX || context->gc_mode == FVM_GC_SUSPENDED)
    {
        return false;
    }
    const unsigned long threshold = allocation_threshold(context);
    const unsigned long start = background.graph ? background.graph->debt : threshold;
    return context->gc_allocations < start || context->gc_allocations - start < threshold;
}


/* [GC:] EN/RU: See interactive.h. / См. interactive.h. */
extern "C" double fvm_gc_background_accept_ms(const FVM_Context *context)
{
    return context->gc_background.stats.commit.total_ms;
}


/* [GC:] EN/RU: See interactive.h. / См. interactive.h. */
extern "C" int fvm_gc_background_slice_allowed(FVM_Context *context)
{
    return fvm_gc_background_idle(context) || can_defer(context);
}


/* [GC:] EN/RU: See interactive.h. / См. interactive.h. */
extern "C" FVM_Result fvm_gc_background_interactive(FVM_Context *context, int *more)
{
    if (context && can_defer(context))
    {
        if (more)
        {
            *more = !fvm_gc_background_idle(context);
        }
        return FVM_OK;
    }
    return fvm_gc_background_step(context, more);
}


/* [GC:] EN/RU: See background.h. / См. background.h. */
extern "C" FVM_Result fvm_gc_background_step(FVM_Context *context, int *more)
{
    if (more)
    {
        *more = 0;
    }
    if (!context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    if (context->destroying || context->gc_collecting || context->gc_native_depth ||
        context->gc_mode == FVM_GC_SUSPENDED)
    {
        return FVM_OK;
    }
    FVM_GCBackground &background = context->gc_background;
    if (background.graph && background.graph->submitted)
    {
        if (!fvm_gc_workers_ready(background.workers, background.graph))
        {
            return FVM_OK;
        }
        FVM_GCGraph *graph = background.graph;
        background.graph = 0;
        const OwnerTimer timing(background.stats.commit);
        FVM_Result result = commit(context, graph);
        if (result == FVM_OK && more)
        {
            *more = due(context);
        }
        return result;
    }
    if (!background.graph && !due(context))
    {
        return FVM_OK;
    }

    const OwnerTimer timing(background.stats.capture);
    try
    {
        if (!background.graph)
        {
            background.graph = new FVM_GCGraph(context->objects.size(),
                context->gc_strings_traced ? context->strings.size() : 0, context->gc_allocations);
            background.graph->ranges.reserve(background.graph->string_count);
            background.graph->ends.reserve(background.graph->count);
        }
        FVM_GCGraph &graph = *background.graph;
        copy_slice(context, graph, more);
        if (graph.ends.size() != graph.count || graph.ranges.size() != graph.string_count)
        {
            return FVM_OK;
        }
        if (!background.workers)
        {
            background.workers = fvm_gc_runtime_workers(context->runtime);
            if (!background.workers)
            {
                return fvm_gc_collect(context, 0);
            }
        }
        graph.wake = background.wake;
        graph.wake_state = background.wake_state;
        fvm_gc_workers_submit(background.workers, &graph);
        ++background.stats.submitted;
        return FVM_OK;
    }
    catch (const std::bad_alloc &)
    {
        /* [GC:] A failed snapshot has not changed the live heap. Recover
         * progress with the existing precise pass. */
        return fvm_gc_collect(context, 0);
    }
}


/* [GC:] EN/RU: See background.h. / См. background.h. */
extern "C" void fvm_gc_background_notify(FVM_Context *context, void (*wake)(void *), void *state)
{
    context->gc_background.wake = wake;
    context->gc_background.wake_state = state;
}


/* [GC:] EN/RU: See background.h. / См. background.h. */
extern "C" void fvm_gc_background_stats(const FVM_Context *context, FVM_GCBackgroundStats *out)
{
    *out = FVM_GCBackgroundStats();
    if (context)
    {
        const FVM_GCBackground &background = context->gc_background;
        *out = background.stats;
        out->workers = background.workers ? 2 : 0;
        out->released = background.workers ? fvm_gc_workers_released(background.workers) : 0;
        out->pending = background.graph != 0;
    }
}


/* [GC:] EN/RU: See state.hpp. / См. state.hpp. */
void fvm_gc_background_cancel(FVM_Context *context)
{
    FVM_GCBackground &background = context->gc_background;
    FVM_GCGraph *graph = background.graph;
    if (!graph)
    {
        return;
    }
    background.graph = 0;
    if (graph->submitted)
    {
        fvm_gc_workers_cancel(background.workers, graph);
    }
    else
    {
        delete graph;
    }
}
