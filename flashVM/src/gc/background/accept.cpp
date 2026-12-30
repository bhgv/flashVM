/* Copyright (c) 2026 bhgv
 * [GC:] EN: Install certified results or validate changes to a completed graph.
 * RU: Принимать точные результаты или перепроверять изменения готового графа.
 */
#include "accept.hpp"
#include "replacement.hpp"
#include "workers.hpp"
#include "../mark_sweep/collect.hpp"
#include "../../core/runtime.hpp"
#include "flashvm/gc.h"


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
        if (batch->replacement)
        {
            fvm_gc_install_replacement(context, graph, *batch);
        }
        graph.published.swap(batch->published);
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


/* [GC:] EN: Revalidate a completed graph at a safe point. Transfer detached
 * storage to the retirement lane. context and graph belong to this caller.
 * RU: Перепроверить готовый граф в безопасной точке. Передать отсоединённую
 * память очереди освобождения. context и graph принадлежат вызывающему. */
FVM_Result fvm_gc_commit_snapshot(FVM_Context *context, FVM_GCGraph *graph, bool certified)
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
    graph->published.swap(batch->published);
    delete graph;
    if (!batch->objects.empty() || !batch->strings.empty() || !batch->releases.empty() ||
        batch->replacement || !batch->published.empty())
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
