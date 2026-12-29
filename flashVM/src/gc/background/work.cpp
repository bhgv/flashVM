/* Copyright (c) 2026 bhgv
 * [GC:] EN: Trace copied topology and free detached storage off the owner.
 * RU: Обход копии графа и освобождение отсоединённой памяти в фоне.
 */
#include "work.hpp"
#include "../../core/runtime.hpp"


/* [GC:] EN: Mark slot once and put it on the private DFS work stack.
 * RU: Пометить slot один раз и добавить его в закрытый рабочий стек. */
static void mark(fvm_detail::vector<unsigned char> &live, fvm_detail::vector<size_t> &pending, size_t slot)
{
    if (!live[slot])
    {
        live[slot] = 1;
        pending.push_back(slot);
    }
}


/* [GC:] EN/RU: See work.hpp. / См. work.hpp. */
void fvm_gc_trace_snapshot(FVM_GCGraph &graph)
{
    try
    {
        fvm_gc_sort_ranges(graph.ranges);
        fvm_detail::vector<size_t> pending;
        fvm_detail::vector<unsigned char> live;
        live.resize(graph.count);
        for (size_t i = 0; i < graph.roots.size(); ++i)
        {
            mark(live, pending, graph.roots[i]);
        }
        while (!pending.empty())
        {
            const size_t slot = pending.back();
            pending.pop_back();
            const size_t begin = slot ? graph.ends[slot - 1] : 0;
            const size_t end = graph.ends[slot];
            for (size_t i = begin; i < end; ++i)
            {
                mark(live, pending, graph.edges[i]);
            }
        }
        for (size_t i = 0; i < live.size(); ++i)
        {
            if (!live[i])
            {
                graph.candidates.push_back(i);
            }
        }
    }
    catch (const std::bad_alloc &)
    {
        graph.result = FVM_OUT_OF_MEMORY;
    }
    /* [GC:] Dispose of the copied topology on this thread.
     * RU: Освободить копию топологии в фоновом потоке. */
    fvm_detail::vector<size_t> roots, ends, edges;
    graph.roots.swap(roots);
    graph.ends.swap(ends);
    graph.edges.swap(edges);
}


/* [GC:] EN/RU: See work.hpp. / См. work.hpp. */
void fvm_gc_free_retirement(FVM_GCRetirement *batch)
{
    for (size_t i = 0; i < batch->objects.size(); ++i)
    {
        delete batch->objects[i];
    }
    for (size_t i = 0; i < batch->strings.size(); ++i)
    {
        delete[] batch->strings[i];
    }
    delete batch;
}
