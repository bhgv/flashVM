/* Copyright (c) 2026 bhgv
 * [GC:] EN: Trace copied topology and free detached storage off the owner.
 * RU: Обход копии графа и освобождение отсоединённой памяти в фоне.
 */
#include "replacement.hpp"
#include "../../core/runtime.hpp"
#include <algorithm>


/* [GC:] EN/RU: See work.hpp. / См. work.hpp. */
FVM_GCGraph::~FVM_GCGraph()
{
    delete retirement;
}


/* [GC:] EN: Resolve an identity from the copied prefix without reading the heap.
 * RU: Найти номер скопированной записи по идентификатору без чтения кучи. */
static size_t slot_index(const FVM_GCGraph &graph, size_t identity)
{
    if (graph.identities.empty())
    {
        return identity;
    }
    return static_cast<size_t>(std::lower_bound(graph.identities.begin(), graph.identities.end(), identity) -
        graph.identities.begin());
}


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
        if (graph.string_pages.size())
        {
            FVM_GCStringPages prefix;
            graph.string_pages.swap(prefix);
            prefix.materialize(graph.string_origin, graph.ranges, graph.exact ? &graph.strings : 0);
        }
        fvm_gc_sort_ranges(graph.ranges);
        fvm_detail::vector<size_t> pending;
        fvm_detail::vector<unsigned char> live;
        live.resize(graph.count);
        for (size_t i = 0; i < graph.roots.size(); ++i)
        {
            mark(live, pending, slot_index(graph, graph.roots[i]));
        }
        fvm_detail::vector<unsigned char> string_live(graph.exact ? graph.string_count : 0);
        for (size_t i = 0; i < graph.string_roots.size() && !string_live.empty(); ++i)
        {
            fvm_gc_mark_string_range(graph.ranges, graph.string_roots[i], string_live);
        }
        while (!pending.empty())
        {
            const size_t slot = pending.back();
            pending.pop_back();
            const size_t begin = slot ? graph.ends[slot - 1] : 0;
            const size_t end = graph.ends[slot];
            for (size_t i = begin; i < end; ++i)
            {
                mark(live, pending, slot_index(graph, graph.edges[i]));
            }
            if (!string_live.empty())
            {
                const size_t string_begin = slot ? graph.string_ends[slot - 1] : 0;
                for (size_t i = string_begin; i < graph.string_ends[slot]; ++i)
                {
                    fvm_gc_mark_string_range(graph.ranges, graph.string_edges[i], string_live);
                }
            }
        }
        for (size_t i = 0; i < live.size(); ++i)
        {
            if (!live[i])
            {
                graph.candidates.push_back(i);
            }
        }
        try
        {
            fvm_gc_prepare_replacement(graph, live, string_live);
        }
        catch (const std::bad_alloc &)
        {
            graph.exact = false;
        }
    }
    catch (const std::bad_alloc &)
    {
        graph.result = FVM_OUT_OF_MEMORY;
    }
    /* [GC:] Dispose of the copied topology on this thread.
     * RU: Освободить копию топологии в фоновом потоке. */
    fvm_detail::vector<size_t> roots, ends, edges, identities, string_ends, string_edges, string_roots;
    fvm_detail::vector<FVM_ContextString> strings;
    fvm_detail::vector<FVM_Object *> heap;
    fvm_detail::vector<unsigned char> callbacks;
    graph.roots.swap(roots);
    graph.ends.swap(ends);
    graph.edges.swap(edges);
    graph.identities.swap(identities);
    graph.heap.swap(heap);
    graph.callbacks.swap(callbacks);
    graph.strings.swap(strings);
    graph.string_ends.swap(string_ends);
    graph.string_edges.swap(string_edges);
    graph.string_roots.swap(string_roots);
}


/* [GC:] EN/RU: See work.hpp. / См. work.hpp. */
void fvm_gc_free_retirement(FVM_GCRetirement *batch)
{
    for (size_t i = 0; i < batch->objects.size(); ++i)
    {
        FVM_Object *object = batch->objects[i];
        if (object->release_resource)
        {
            /* [GC:] Only exact publication can leave an audited built-in
             * release attached. / Точная приёмка оставляет лишь встроенный деструктор. */
            object->release_resource(object->resource);
        }
        delete object;
    }
    for (size_t i = 0; i < batch->strings.size(); ++i)
    {
        delete[] batch->strings[i];
    }
    delete batch;
}
