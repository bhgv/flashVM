/* Copyright (c) 2026 bhgv
 * [GC:] EN: Trace copied topology and free detached storage off the owner.
 * RU: Обход копии графа и освобождение отсоединённой памяти в фоне.
 */
#include "replacement.hpp"
#include "../../core/runtime.hpp"
#include "../common/edges.hpp"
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


namespace
{


/* [GC:] EN: One opaque address in the sorted worker index.
 * RU: Непрозрачный адрес в упорядоченном индексе потока GC. */
struct AddressSlot
{
    size_t address; /* Opaque address of an object in the captured heap prefix. */
    size_t row;     /* Corresponding heap row. */


    /* [GC:] EN: Order entries by address. / RU: Упорядочить записи по адресу. */
    bool operator<(const AddressSlot &other) const
    {
        return address < other.address;
    }
};


/* [GC:] EN: Resolve addresses from retained pages against the job's heap
 * prefix. Only addresses and ordinals are compared, even after cancellation.
 * RU: Сопоставлять адреса из удерживаемых страниц с префиксом кучи задания.
 * Даже после отмены сравниваются только адреса и номера. */
struct TracePublished
{
    FVM_GCGraph &graph;                           /* Retained job and worker-completed coverage flags. */
    fvm_detail::vector<unsigned char> &live;      /* Worker-local object marks. */
    fvm_detail::vector<size_t> &pending;           /* Worker-local object stack. */
    fvm_detail::vector<unsigned char> &strings;   /* Worker-local string marks. */
    fvm_detail::vector<AddressSlot> addresses;     /* Opaque addresses in the sampled heap. */
    bool strings_covered;                         /* Every string of the current source matched a range. */


    /* [GC:] EN: Initialize marks and pending borrowed from the tracing pass.
     * RU: Принять заимствованные метки и очередь из прохода сборки. */
    TracePublished(FVM_GCGraph &job, fvm_detail::vector<unsigned char> &objects,
                   fvm_detail::vector<size_t> &stack, fvm_detail::vector<unsigned char> &strings)
        : graph(job), live(objects), pending(stack), strings(strings), strings_covered(false)
    {
    }


    /* [GC:] EN: Build a compact index from the job's opaque object handles.
     * RU: Построить плотный индекс из непрозрачных указателей задания. */
    void index()
    {
        addresses.resize(graph.heap.size());
        for (size_t i = 0; i < graph.heap.size(); ++i)
        {
            const AddressSlot entry = {reinterpret_cast<size_t>(graph.heap[i]), i};
            addresses[i] = entry;
        }
        if (!addresses.empty())
        {
            std::sort(addresses.begin(), addresses.end());
        }
    }


    /* [GC:] EN: Mark one opaque object address if it occurs in the sampled heap.
     * RU: Пометить непрозрачный адрес объекта, если он входит в снимок. */
    static void object(void *state, FVM_Object *object)
    {
        TracePublished &trace = *static_cast<TracePublished *>(state);
        if (trace.addresses.empty())
        {
            return;
        }
        const AddressSlot key = {reinterpret_cast<size_t>(object), 0};
        const AddressSlot *const end = trace.addresses.end();
        const AddressSlot *slot = std::lower_bound(trace.addresses.begin(), trace.addresses.end(), key);
        if (slot != end && slot->address == key.address)
        {
            mark(trace.live, trace.pending, slot->row);
        }
    }


    /* [GC:] EN: Mark the descriptor containing the string address text.
     * RU: Пометить описание, содержащее адрес строки text. */
    static void string(void *state, const char *text)
    {
        TracePublished &trace = *static_cast<TracePublished *>(state);
        const size_t offset = reinterpret_cast<size_t>(text) - trace.graph.string_origin;
        if (trace.strings.empty() || !fvm_gc_mark_string_range(trace.graph.ranges, offset, trace.strings))
        {
            trace.strings_covered = false;
        }
    }


    /* [GC:] EN: Visit published sources of row or the roots at graph.count.
     * RU: Обойти опубликованные источники row либо корни в graph.count. */
    void visit(size_t row)
    {
        if (graph.published.empty())
        {
            return;
        }
        const FVM_GCVisitor visitor = {this, object, string, 0};
        FVM_GCPublishedRow *const end = graph.published.end();
        FVM_GCPublishedRow *item = std::lower_bound(graph.published.begin(), end, row, fvm_gc_before_published_row);
        for (; item != end && item->row == row; ++item)
        {
            strings_covered = true;
            item->pages.visit(visitor);
            item->strings_covered = strings_covered;
        }
    }
};
}


/* [GC:] EN/RU: See work.hpp. / См. work.hpp. */
void fvm_gc_trace_snapshot(FVM_GCGraph &graph)
{
    try
    {
        if (graph.object_pages.size())
        {
            FVM_GCHeapPages prefix;
            graph.object_pages.swap(prefix);
            prefix.materialize_heap(graph.heap,
                graph.last_identity == graph.count - 1 ? 0 : &graph.identities);
        }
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
        if (graph.remark_depth)
        {
            /* [GC:] EN: Keep the preceding pass's survivors and allocations
             * made since. Their current outgoing edges can rescue suspects.
             * RU: Сохранить выжившие и новые объекты. Их текущие ссылки
             * могут восстановить достижимость кандидатов. */
            size_t suspect = 0;
            for (size_t slot = 0; slot < graph.count; ++slot)
            {
                if (suspect < graph.remark_slots.size() && graph.remark_slots[suspect] == slot)
                {
                    ++suspect;
                }
                else
                {
                    mark(live, pending, slot);
                }
            }
        }
        fvm_detail::vector<unsigned char> string_live(
            graph.exact || !graph.published.empty() ? graph.string_count : 0);
        TracePublished published(graph, live, pending, string_live);
        if (!graph.published.empty())
        {
            published.index();
            published.visit(graph.count);
        }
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
            published.visit(slot);
            if (graph.exact && !string_live.empty())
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
        graph.all_strings_live = string_live.size() == graph.string_count &&
            (string_live.empty() || std::find(string_live.begin(), string_live.end(), 0) == string_live.end());
        try
        {
            fvm_gc_prepare_replacement(graph, live, string_live);
            if (graph.exact && !graph.retirement && !graph.full)
            {
                /* [GC:] EN: Even an all-live exact result owns metadata.
                 * Give acceptance an allocation-free transfer to retirement.
                 * RU: Даже точный результат без мусора владеет метаданными.
                 * Подготовить передачу на освобождение без выделения у владельца. */
                graph.retirement = new FVM_GCRetirement;
            }
        }
        catch (const std::bad_alloc &)
        {
            graph.exact = false;
            if (graph.full)
            {
                graph.result = FVM_OUT_OF_MEMORY;
            }
        }
        graph.string_marks.swap(string_live);
    }
    catch (const std::bad_alloc &)
    {
        graph.result = FVM_OUT_OF_MEMORY;
    }
    /* [GC:] Dispose of the copied topology on this thread.
     * RU: Освободить копию топологии в фоновом потоке. */
    fvm_detail::vector<size_t> roots, ends, edges, identities, string_ends, string_edges, string_roots, remark_slots;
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
    graph.remark_slots.swap(remark_slots);
}


/* [GC:] EN/RU: See work.hpp. / См. work.hpp. */
void fvm_gc_free_retirement(FVM_GCRetirement *batch)
{
    for (size_t i = 0; i < batch->releases.size(); ++i)
    {
        const FVM_GCResourceRelease &release = batch->releases[i];
        release.release(release.payload);
    }
    for (size_t i = 0; i < batch->objects.size(); ++i)
    {
        FVM_Object *object = batch->objects[i];
        if (object->release_resource)
        {
            /* [GC:] The owner detaches only audited callbacks with the batch.
             * RU: С пакетом отделяются только проверенные функции освобождения. */
            object->release_resource(object->resource);
        }
        delete object;
    }
    for (size_t i = 0; i < batch->strings.size(); ++i)
    {
        delete[] batch->strings[i];
    }
    while (batch->string_nodes)
    {
        FVM_StringIndexEntry *node = batch->string_nodes;
        batch->string_nodes = node->next;
        delete[] reinterpret_cast<char *>(node->first);
        delete node;
    }
    delete batch;
}
