/* Copyright (c) 2026 bhgv
 * [GC:] EN: Capture bounded heap slices and commit returned GC work at safe points.
 * RU: Копирование порций кучи и принятие результатов GC в безопасных точках.
 */
#include "state.hpp"
#include "interactive.h"
#include "workers.hpp"
#include "capture.hpp"
#include "replacement.hpp"
#include "../mark_sweep/collect.hpp"
#include "../../core/runtime.hpp"
#include "../../../ports/monotonic_port.h"
#include "flashvm/gc.h"
#include <limits.h>


/* [GC:] EN: Install an exact worker result while its owner certificate still
 * holds. Heap and retirement descriptors were prepared off this thread.
 * RU: Принять точный результат при действующем допуске владельца.
 * Таблицы живых объектов и освобождения подготовлены в фоне. */
static void accept_exact(FVM_Context *context, FVM_GCGraph &graph)
{
    FVM_GCBackground &background = context->gc_background;
    if (graph.retirement)
    {
        FVM_GCRetirement *batch = graph.retirement;
        graph.retirement = 0;
        fvm_gc_install_replacement(context, graph, *batch);
        background.stats.detached += static_cast<unsigned long>(batch->objects.size());
        if (!fvm_gc_workers_retire(background.workers, batch))
        {
            background.retirement = batch;
        }
    }
    context->gc_allocations -= graph.debt;
    ++background.stats.completed;
    ++background.stats.exact;
}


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


/* [GC:] EN: Revalidate a completed graph at a safe point. Transfer detached
 * storage to the retirement lane. context and graph belong to this caller.
 * RU: Перепроверить готовый граф в безопасной точке. Передать отсоединённую
 * память очереди освобождения. context и graph принадлежат вызывающему. */
static FVM_Result commit(FVM_Context *context, FVM_GCGraph *graph, bool certified)
{
    FVM_GCBackground &background = context->gc_background;
    if (graph->result != FVM_OK)
    {
        delete graph;
        return fvm_gc_collect(context, 0);
    }
    if (certified && graph->exact)
    {
        accept_exact(context, *graph);
        delete graph;
        return FVM_OK;
    }
    FVM_GCRetirement *batch = new (std::nothrow) FVM_GCRetirement;
    if (!batch)
    {
        delete graph;
        return fvm_gc_collect(context, 0);
    }
    if (graph->retirement)
    {
        batch->replacement = graph->retirement->replacement;
        graph->retirement->replacement = 0;
    }
    FVM_Result result = fvm_gc_run(context, graph, batch, 0);
    delete graph;
    if (!batch->objects.empty() || !batch->strings.empty() || batch->replacement)
    {
        if (!fvm_gc_workers_retire(background.workers, batch))
        {
            background.retirement = batch;
        }
    }
    else
    {
        delete batch;
    }
    return result;
}


/* [GC:] EN: Leave an unaccepted retirement batch on its owner until a later turn.
 * RU: Оставить непринятый пакет освобождения у владельца до следующего прохода. */
static bool publish_retirement(FVM_GCBackground &background)
{
    if (background.retirement)
    {
        if (!fvm_gc_workers_retire(background.workers, background.retirement))
        {
            return false;
        }
        background.retirement = 0;
    }
    return true;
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
    return !context->gc_background.graph && !context->gc_background.retirement && !due(context);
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
    if (background.graph && background.graph->urgent)
    {
        return false;
    }
    const unsigned long threshold = allocation_threshold(context);
    const unsigned long start = background.graph ? background.graph->debt : threshold;
    return context->gc_allocations < start || context->gc_allocations - start < threshold;
}


/* [GC:] EN: Advance an owner pass with optional certification and pressure.
 * RU: Продвинуть проход с необязательным допуском и признаком давления. */
static FVM_Result background_step(FVM_Context *context, int *more, const void *frame, bool urgent);


/* [GC:] EN/RU: See interactive.h. / См. interactive.h. */
extern "C" double fvm_gc_background_accept_ms(const FVM_Context *context)
{
    return context->gc_background.stats.commit.total_ms;
}


/* [GC:] EN/RU: See interactive.h. / См. interactive.h. */
extern "C" double fvm_gc_background_capture_ms(const FVM_Context *context)
{
    return context->gc_background.stats.capture.total_ms;
}


/* [GC:] EN/RU: See interactive.h. / См. interactive.h. */
extern "C" int fvm_gc_background_slice_allowed(FVM_Context *context)
{
    return fvm_gc_background_idle(context) || can_defer(context);
}


/* [GC:] EN/RU: See interactive.h. / См. interactive.h. */
extern "C" FVM_Result fvm_gc_background_interactive(FVM_Context *context, int *more)
{
    if (context)
    {
        context->gc_background.frame = 0;
    }
    if (context && can_defer(context))
    {
        publish_retirement(context->gc_background);
        if (more)
        {
            *more = context->gc_background.retirement || !fvm_gc_background_idle(context);
        }
        return FVM_OK;
    }
    return background_step(context, more, 0, true);
}


/* [GC:] EN: Advance the automatic pass. A non-null frame certifies that edges
 * can only disappear until the caller revokes it. A general owner turn revokes it.
 * RU: Продвинуть автоматическую сборку. При ненулевом frame ссылки могут
 * только исчезать до отзыва допуска. Обычный проход отзывает допуск. */
static FVM_Result background_step(FVM_Context *context, int *more, const void *frame, bool urgent)
{
    if (more)
    {
        *more = 0;
    }
    if (!context)
    {
        return FVM_INVALID_ARGUMENT;
    }
    FVM_GCBackground &background = context->gc_background;
    if (background.frame != frame)
    {
        background.frame = 0;
    }
    if (!publish_retirement(background))
    {
        if (more)
        {
            *more = 1;
        }
        return FVM_OK;
    }
    if (context->destroying || context->gc_collecting || context->gc_native_depth ||
        context->gc_mode == FVM_GC_SUSPENDED)
    {
        return FVM_OK;
    }
    if (background.graph && background.graph->submitted)
    {
        const int ready = fvm_gc_workers_ready(background.workers, background.graph);
        if (ready <= 0)
        {
            if (more && ready < 0)
            {
                *more = 1;
            }
            return FVM_OK;
        }
        FVM_GCGraph *graph = background.graph;
        background.graph = 0;
        const bool certified = background.frame != 0;
        background.frame = 0;
        const OwnerTimer timing(background.stats.commit);
        FVM_Result result = commit(context, graph, certified);
        if (result == FVM_OK && more)
        {
            *more = background.retirement || due(context);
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
            /* [GC:] Weak observers, sampling and debugger allocations require
             * owner-side cleanup. / Для них нужна обработка у владельца. */
            const bool exact = frame && !context->gc_weak_objects && !context->avm2_sampler &&
                context->crash.blocks.empty();
            background.graph = new FVM_GCGraph(context->objects.size(),
                context->objects.empty() ? 0 : context->objects.back()->gc_slot,
                context->gc_strings_traced ? context->strings.size() : 0, context->gc_allocations, exact);
            background.frame = exact ? frame : 0;
            background.graph->urgent = urgent;
            FVM_GCGraph &graph = *background.graph;
            if (graph.string_count)
            {
                graph.string_origin = reinterpret_cast<size_t>(context->strings[0].data);
                if (context->string_pages.size() == graph.string_count)
                {
                    FVM_GCStringPages prefix(context->string_pages);
                    graph.string_pages.swap(prefix);
                }
                else
                {
                    graph.ranges.reserve(graph.string_count);
                }
            }
            background.graph->ends.reserve(background.graph->count);
        }
        FVM_GCGraph &graph = *background.graph;
        graph.exact = graph.exact && background.frame;
        if (!graph.captured)
        {
            fvm_gc_capture_slice(context, graph, more);
        }
        if (!graph.captured)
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
        if (fvm_gc_workers_submit(background.workers, &graph))
        {
            ++background.stats.submitted;
        }
        else if (more)
        {
            *more = 1;
        }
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
extern "C" FVM_Result fvm_gc_background_step(FVM_Context *context, int *more)
{
    return background_step(context, more, 0, false);
}


/* [GC:] EN/RU: See interactive.h. / См. interactive.h. */
extern "C" FVM_Result fvm_gc_background_activation(FVM_Context *context, const void *frame)
{
    if (context->gc_background.frame != frame)
    {
        context->gc_background.frame = 0;
    }
    if (can_defer(context) && !context->gc_background.frame)
    {
        publish_retirement(context->gc_background);
        return FVM_OK;
    }
    return background_step(context, 0, frame, true);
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
    background.frame = 0;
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


/* [GC:] EN/RU: See state.hpp. / См. state.hpp. */
void fvm_gc_background_shutdown(FVM_Context *context)
{
    fvm_gc_background_cancel(context);
    FVM_GCRetirement *retirement = context->gc_background.retirement;
    if (retirement)
    {
        context->gc_background.retirement = 0;
        fvm_gc_free_retirement(retirement);
    }
}
