/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish bounded snapshots of owner-local reference storage.
 * RU: Публиковать ограниченные порции копии ссылок владельца.
 */
#include "capture.hpp"
#include "workers.hpp"
#include "epoch.hpp"
#include "../common/edges.hpp"
#include "../common/leaf_release.hpp"
#include "../../core/runtime.hpp"
#include <memory>


/* [GC:] EN/RU: See capture.hpp. / См. capture.hpp. */
FVM_GCGraph *fvm_gc_create_snapshot(FVM_Context *context, bool exact)
{
    std::auto_ptr<FVM_GCGraph> graph(new FVM_GCGraph(context->objects.size(),
        context->objects.empty() ? 0 : context->objects.back()->gc_slot,
        context->gc_strings_traced ? context->strings.size() : 0, context->gc_allocations, exact));
    graph->lost = context->gc_background.loss_debt;
    graph->pins = context->gc_background.pins;
    if (context->object_pages.size() == graph->count)
    {
        FVM_GCHeapPages prefix(context->object_pages);
        graph->object_pages.swap(prefix);
    }
    if (graph->string_count)
    {
        graph->string_origin = reinterpret_cast<size_t>(context->strings[0].data);
        if (context->string_pages.size() == graph->string_count)
        {
            FVM_GCStringPages prefix(context->string_pages);
            graph->string_pages.swap(prefix);
        }
        else
        {
            graph->ranges.reserve(graph->string_count);
        }
    }
    graph->ends.reserve(graph->count);
    return graph.release();
}


/* [GC:] EN: Adapt one owner traversal to a copied root or adjacency vector.
 * RU: Передать результаты обхода владельцем в копию списка корней или рёбер. */
struct CopyEdges
{
    FVM_Context *context;          /* Borrowed only while the owner copies. */
    FVM_GCGraph &graph;                 /* Draft defining sampled bounds and storage. */
    fvm_detail::vector<size_t> *output;  /* Destination of copied slot indices. */
    fvm_detail::vector<size_t> *strings; /* Destination of copied string views. */
    size_t row;                         /* Current heap row, or count for roots. */
};


/* [GC:] EN: Copy object's slot if it belongs to the captured prefix. Later
 * objects are kept and their current edges checked at publication.
 * RU: Скопировать номер object из префикса. Более новые объекты сохраняются,
 * а их ссылки проверяются при принятии результата. */
static void copy_slot(void *state, FVM_Object *object)
{
    const CopyEdges &copy = *static_cast<const CopyEdges *>(state);
    if (copy.graph.count && object && object->owner == copy.context && object->gc_slot <= copy.graph.last_identity)
    {
        copy.output->push_back(object->gc_slot);
    }
}


/* [GC:] EN: Copy an address as an offset; the worker resolves owned ranges.
 * RU: Скопировать адрес как смещение. Диапазон выделения найдёт поток GC. */
static void copy_string(void *state, const char *string)
{
    const CopyEdges &copy = *static_cast<const CopyEdges *>(state);
    if (string && copy.graph.exact && copy.graph.string_count)
    {
        copy.strings->push_back(reinterpret_cast<size_t>(string) - copy.graph.string_origin);
    }
}


/* [GC:] EN: Retain the immutable version for the worker. The owner never
 * visits its entries. / Удержать версию для GC без обхода записей владельцем. */
static bool publish_row(void *state, const FVM_GCReferencePages &pages)
{
    const CopyEdges &copy = *static_cast<const CopyEdges *>(state);
    const FVM_GCPublishedRow row = {copy.row, pages, false};
    copy.graph.published.push_back(row);
    FVM_GCBackgroundStats &stats = copy.context->gc_background.stats;
    if (copy.row == copy.graph.count)
    {
        ++stats.versioned_roots;
    }
    else
    {
        ++stats.versioned_edges;
    }
    return true;
}


/* [GC:] EN: Copy at most one slice of stable string descriptors per object
 * slice. Later appends stay in the owner tail. Any rollback cancels the draft.
 * RU: За одну порцию объектов скопировать не больше одной порции описаний
 * строк. Остаток обработает владелец. Откат отменяет снимок. */
static void copy_ranges(const FVM_Context &context, FVM_GCGraph &graph)
{
    FVM_StringGCRanges &ranges = graph.ranges;
    if (graph.string_pages.size() == graph.string_count || ranges.size() == graph.string_count)
    {
        return;
    }
    const size_t count = graph.string_count;
    size_t left = FVM_GC_CAPTURE_ENTRY_LIMIT;
    for (size_t i = ranges.size(); i < count && left; ++i, --left)
    {
        const FVM_ContextString &item = context.strings[i];
        const FVM_StringGCRange range = {reinterpret_cast<size_t>(item.data) - graph.string_origin, item.length, i};
        ranges.push_back(range);
        if (graph.exact)
        {
            FVM_ContextString snapshot = item;
            snapshot.slot = 0;
            graph.strings.push_back(snapshot);
        }
    }
}


/* [GC:] EN: Extend the owner-local draft. Set more when another safe point
 * can advance it. The last slice also publishes copied activation roots.
 * RU: Дополнить черновик владельца. Установить more, когда нужна следующая
 * безопасная точка. Последняя порция копирует и корни вызовов. */
void fvm_gc_capture_slice(FVM_Context *context, FVM_GCGraph &graph, int *more)
{
    copy_ranges(*context, graph);
    CopyEdges copy = {context, graph, &graph.edges, &graph.string_edges, 0};
    const FVM_GCVisitor visitor = {&copy, copy_slot, graph.string_count ? copy_string : 0, publish_row};
    const size_t first = graph.ends.size();
    const size_t left = graph.count - first;
    const size_t end = first + (left < FVM_GC_CAPTURE_ROW_LIMIT ? left : FVM_GC_CAPTURE_ROW_LIMIT);
    const bool copy_heap = graph.object_pages.size() != graph.count;
    size_t entries_left = FVM_GC_CAPTURE_ENTRY_LIMIT;
    for (size_t i = first; i < end; ++i)
    {
        FVM_Object *object = context->objects[i];
        copy.row = i;
        const size_t entries = fvm_gc_edge_entries(object, true);
        if (!graph.full && entries > FVM_GC_CAPTURE_ENTRY_LIMIT)
        {
            /* [GC:] Missing edges can only add candidates. The owner checks all
             * retained objects again before detaching anything.
             * RU: Пропущенные ссылки лишь добавляют кандидатов. Перед отсоединением
             * владелец заново проверит все сохранённые объекты. */
            ++context->gc_background.stats.omitted_rows;
            graph.exact = false;
        }
        else
        {
            if (!graph.full && entries > entries_left)
            {
                break;
            }
            if (!graph.full)
            {
                entries_left -= entries;
            }
            fvm_gc_visit_edges(object, visitor);
        }
        if (copy_heap)
        {
            if (graph.last_identity != graph.count - 1)
            {
                graph.identities.push_back(object->gc_slot);
            }
            graph.heap.push_back(object);
        }
        if (graph.exact)
        {
            if (graph.allow_replacement)
            {
                graph.callbacks.push_back(!fvm_gc_leaf_release(*object) || (object->metatable && !object->finalized));
            }
            if (graph.string_count)
            {
                graph.string_ends.push_back(graph.string_edges.size());
            }
        }
        graph.ends.push_back(graph.edges.size());
        if (!graph.pins.valid() && object->gc_pins)
        {
            graph.roots.push_back(object->gc_slot);
        }
    }
    if (graph.ends.size() == graph.count &&
        (graph.string_pages.size() == graph.string_count || graph.ranges.size() == graph.string_count))
    {
        copy.output = &graph.roots;
        copy.strings = &graph.string_roots;
        copy.row = graph.count;
        visitor.publish(graph.pins);
        graph.pins.clear();
        fvm_gc_visit_roots(context, visitor);
        graph.captured = true;
    }
    else if (more)
    {
        *more = 1;
    }
}


/* [GC:] EN/RU: See capture.hpp. / См. capture.hpp. */
FVM_GCGraph *fvm_gc_trace_manual(FVM_Context *context, bool replace, size_t newborn, bool preserve)
{
    std::auto_ptr<FVM_GCGraph> graph(fvm_gc_create_snapshot(context, true));
    graph->full = true;
    graph->allow_replacement = replace;
    while (!graph->captured)
    {
        fvm_gc_capture_slice(context, *graph, 0);
    }
    for (size_t i = preserve ? 0 : newborn; i < graph->count; ++i)
    {
        const FVM_Object *object = context->objects[i];
        if (i >= newborn || object->gc_marked)
        {
            graph->roots.push_back(object->gc_slot);
        }
    }
    fvm_gc_workers_trace_wait(context->gc_background.workers, graph.get());
    ++context->gc_background.stats.manual_traces;
    return graph.release();
}


/* [GC:] EN/RU: See epoch.hpp. / См. epoch.hpp. */
void fvm_gc_background_store(FVM_Context *context, const FVM_Value &value)
{
    FVM_GCBackground &background = context->gc_background;
    if (!background.frame || background.graph->submitted)
    {
        return;
    }
    FVM_GCGraph &graph = *background.graph;
    if (value.type != FVM_VALUE_OBJECT && !value.metatable &&
        (value.type != FVM_VALUE_STRING || !graph.string_count))
    {
        return;
    }
    if (++graph.stores > FVM_GC_CAPTURE_ENTRY_LIMIT)
    {
        background.frame = 0;
        return;
    }
    try
    {
        CopyEdges copy = {context, graph, &graph.roots, &graph.string_roots, graph.count};
        const FVM_GCVisitor visitor = {&copy, copy_slot, copy_string, 0};
        visitor.value(value);
    }
    catch (const std::bad_alloc &)
    {
        /* [GC:] Keep the write and require ordinary revalidation. / Проверить запись обычным обходом. */
        background.frame = 0;
    }
}
