/* Copyright (c) 2026 bhgv
 * [GC:] EN: Install certified results or validate changes to a completed graph.
 * RU: Принимать точные результаты или перепроверять изменения готового графа.
 */
#include "accept.hpp"
#include "replacement.hpp"
#include "capture.hpp"
#include "workers.hpp"
#include "../mark_sweep/collect.hpp"
#include "../../core/runtime.hpp"
#include "flashvm/gc.h"


/* [GC:] EN: Install an exact worker result while its owner certificate still
 * holds. Consume the graph, passing it to the worker with any detached heap.
 * RU: Принять точный результат при действующем допуске владельца.
 * Граф передаётся потоку освобождения вместе с отсоединёнными данными. */
static void accept_exact(FVM_Context *context, FVM_GCGraph *graph)
{
    FVM_GCBackground &background = context->gc_background;
    context->gc_allocations -= graph->debt;
    background.loss_debt -= graph->lost;
    ++background.stats.completed;
    ++background.stats.exact;
    if (graph->retirement)
    {
        FVM_GCRetirement *batch = graph->retirement;
        graph->retirement = 0;
        if (batch->replacement)
        {
            fvm_gc_install_replacement(context, *graph, *batch);
        }
        graph->published.swap(batch->published);
        batch->snapshot = graph;
        background.stats.detached += static_cast<unsigned long>(batch->objects.size());
        if (!fvm_gc_workers_retire(background.workers, batch))
        {
            background.retirement = batch;
        }
    }
    else
    {
        delete graph;
    }
}


/* [GC:] EN: Revalidate a completed graph at a safe point. Transfer detached
 * storage to the retirement lane. context and graph belong to this caller.
 * RU: Перепроверить готовый граф в безопасной точке. Передать отсоединённую
 * память очереди освобождения. context и graph принадлежат вызывающему. */
FVM_Result fvm_gc_commit_snapshot(FVM_Context *context, FVM_GCGraph *graph, bool certified)
{
    FVM_GCBackground &background = context->gc_background;
    if (graph->result != FVM_OK)
    {
        const FVM_Result failure = graph->result;
        delete graph;
        background.retry_requested = true;
        return failure;
    }
    if (certified && graph->exact)
    {
        accept_exact(context, graph);
        return FVM_OK;
    }
    FVM_GCRetirement *batch = new (std::nothrow) FVM_GCRetirement;
    if (!batch)
    {
        delete graph;
        background.retry_requested = true;
        return FVM_OUT_OF_MEMORY;
    }
    if (graph->retirement)
    {
        batch->replacement = graph->retirement->replacement;
        graph->retirement->replacement = 0;
    }
    FVM_Result result = fvm_gc_run(context, graph, batch, 0);
    if (result == FVM_OUT_OF_MEMORY)
    {
        background.retry_requested = true;
    }
    graph->published.swap(batch->published);
    batch->snapshot = graph;
    if (!fvm_gc_workers_retire(background.workers, batch))
    {
        background.retirement = batch;
    }
    return result;
}


/* [GC:] EN/RU: See accept.hpp. / См. accept.hpp. */
FVM_Result fvm_gc_commit_manual(FVM_Context *context, FVM_GCRetirement *batch, unsigned long *reclaimed)
{
    FVM_GCBackground &background = context->gc_background;
    FVM_GCGraph *graph = 0;
    FVM_Result result = FVM_OK;
    if (!context->gc_weak_objects && !context->avm2_sampler && context->crash.blocks.empty())
    {
        try
        {
            graph = fvm_gc_create_snapshot(context, true);
            graph->full = true;
            while (!graph->captured)
            {
                fvm_gc_capture_slice(context, *graph, 0);
            }
            fvm_gc_workers_trace_wait(background.workers, graph);
            ++background.stats.manual_traces;
            result = graph->result;
        }
        catch (const std::bad_alloc &)
        {
            result = FVM_OUT_OF_MEMORY;
        }
    }

    if (result == FVM_OK && graph && graph->exact)
    {
        if (graph->retirement)
        {
            delete batch;
            batch = graph->retirement;
            graph->retirement = 0;
            if (batch->replacement)
            {
                fvm_gc_install_replacement(context, *graph, *batch);
            }
        }
        if (reclaimed)
        {
            *reclaimed = static_cast<unsigned long>(batch->objects.size());
        }
        ++background.stats.manual_exact;
        context->gc_allocations = 0;
        background.loss_debt = 0;
    }
    else if (result == FVM_OK)
    {
        /* [GC:] EN: Callbacks, weak observers and debugger bookkeeping still
         * require the current-heap path. No speculative plan is installed.
         * RU: Колбэки, слабые ссылки и отладчик требуют проверки живой кучи.
         * Не устанавливать предварительный план. */
        result = fvm_gc_run(context, 0, batch, reclaimed);
    }
    if (graph)
    {
        graph->published.swap(batch->published);
        batch->snapshot = graph;
    }
    FVM_GCRetirement *prior = background.retirement;
    background.retirement = 0;
    background.stats.detached += static_cast<unsigned long>(batch->objects.size());
    fvm_gc_workers_retire_wait(background.workers, prior, batch);
    return result;
}
