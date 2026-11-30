/* Copyright (c) 2026 bhgv
 * [GC:] EN: Validate reachability, run finalizers and unlink collectible storage.
 * RU: Проверка достижимости, финализация и отсоединение памяти.
 */
#include "collect.hpp"
#include "strings.hpp"
#include "../background/work.hpp"
#include "../common/edges.hpp"
#include "flashvm/metamethod.h"


/* [GC:] EN: The pending stack contains only this owner's objects.
 * RU: В рабочем стеке только объекты текущего владельца. */
struct LiveTrace
{
    FVM_Context *context;                      /* Borrowed throughout this safe point. */
    FVM_StringGCPlan *strings;                  /* Borrowed optional string ownership plan. */
    fvm_detail::vector<FVM_Object *> pending;   /* Marked objects whose outgoing edges remain. */
};


/* [GC:] EN: Add a newly discovered object to the live trace.
 * RU: Добавить найденный объект в проход по живым ссылкам. */
static void mark_object(void *data, FVM_Object *object)
{
    LiveTrace &trace = *static_cast<LiveTrace *>(data);
    if (object && !object->gc_marked && object->owner == trace.context)
    {
        object->gc_marked = true;
        trace.pending.push_back(object);
    }
}


/* [GC:] EN: Mark the buffer containing a reachable string view.
 * RU: Пометить буфер, содержащий достижимое представление строки. */
static void mark_string(void *data, const char *string)
{
    static_cast<LiveTrace *>(data)->strings->mark(string);
}


/* [GC:] EN: Seed reachability from the current roots and newborn prefix limit.
 * If graph is present, also seed every object outside its candidate set and
 * follow their CURRENT edges. This protects all late setters, pins and roots
 * even when the copied rows came from different safe points. Preserve earlier
 * marks on a callback remark. Only this owner can read these live edges.
 * RU: Начать с текущих корней и объектов, созданных после newborn. При graph
 * сохранить всё вне набора кандидатов и обойти их ТЕКУЩИЕ ссылки. Это защищает
 * записи и удержания после запроса даже при копировании графа по частям.
 * При повторе после колбэков прежние метки остаются. Живые ссылки читает владелец. */
static void mark_live(FVM_Context *context, FVM_StringGCPlan &strings, size_t newborn,
    const FVM_GCGraph *graph, bool preserve)
{
    LiveTrace trace;
    trace.context = context;
    trace.strings = &strings;
    const FVM_GCVisitor visitor = {&trace, mark_object, context->gc_strings_traced ? mark_string : 0};
    for (size_t i = 0; i < context->objects.size(); ++i)
    {
        FVM_Object *object = context->objects[i];
        if (!preserve)
        {
            object->gc_marked = graph && (i >= graph->count || graph->live[i]);
        }
        if (preserve && object->gc_marked)
        {
            trace.pending.push_back(object);
        }
    }
    if (graph)
    {
        /* [GC:] Start with kept rows without putting the entire live set on the work stack. */
        for (size_t i = 0; i < context->objects.size(); ++i)
        {
            if (i >= graph->count || graph->live[i])
            {
                fvm_gc_visit_edges(context->objects[i], visitor);
            }
        }
    }
    fvm_gc_visit_roots(context, visitor);
    for (size_t i = 0; i < context->objects.size(); ++i)
    {
        if (i >= newborn || context->objects[i]->gc_pins)
        {
            mark_object(&trace, context->objects[i]);
        }
    }
    while (!trace.pending.empty())
    {
        FVM_Object *object = trace.pending.back();
        trace.pending.pop_back();
        fvm_gc_visit_edges(object, visitor);
    }
}


/* [GC:] EN: Run callbacks and compact the owner table. Reserve the retirement
 * batch before callbacks. A background remark only extends the retained set,
 * so a candidate made unreachable by a finalizer waits until the next pass.
 * RU: Вызвать колбэки и уплотнить таблицу владельца. Зарезервировать пакет до
 * колбэков. Фоновая перемаркировка только расширяет множество живых, поэтому
 * объект, отсоединённый финализатором, ждёт следующего прохода. */
static FVM_Result collect(FVM_Context *context, const FVM_GCGraph *graph, FVM_GCRetirement *retired,
    unsigned long *reclaimed)
{
    const size_t original_count = context->objects.size();
    FVM_StringGCPlan strings(context);
    strings.reset();
    mark_live(context, strings, original_count, graph, false);
    if (retired)
    {
        size_t candidates = 0;
        for (size_t i = 0; i < original_count; ++i)
        {
            if (!context->objects[i]->gc_marked)
            {
                ++candidates;
            }
        }
        retired->objects.reserve(candidates);
        if (context->gc_strings_traced)
        {
            retired->strings.reserve(context->strings.size());
        }
    }

    FVM_Result status = FVM_OK;
    bool remark = !graph;
    for (size_t i = 0; i < original_count; ++i)
    {
        FVM_Object *object = context->objects[i];
        if (!object->gc_marked)
        {
            remark = remark || (!object->finalized && object->metatable);
            FVM_Result result = fvm_meta_finalize(context, object);
            if (result == FVM_OUT_OF_MEMORY && !object->finalized)
            {
                /* [GC:] Retry a finalizer that could not even enter its callback. */
                return result;
            }
            if (status == FVM_OK)
            {
                status = result;
            }
        }
    }
    if (remark)
    {
        strings.reset();
        mark_live(context, strings, original_count, 0, graph != 0);
    }

    bool released_resources = false;
    for (size_t i = 0; i < context->objects.size(); ++i)
    {
        FVM_Object *object = context->objects[i];
        if (!object->gc_marked)
        {
            released_resources = released_resources || object->release_resource;
            FVM_Result result = fvm_release_object_resource(context, object);
            if (status == FVM_OK)
            {
                status = result;
            }
        }
    }
    if (released_resources)
    {
        /* [GC:] Resource callbacks can publish new edges to released shells. */
        mark_live(context, strings, original_count, 0, true);
    }

    unsigned long freed = 0;
    size_t kept = 0;
    for (size_t i = 0; i < context->objects.size(); ++i)
    {
        FVM_Object *object = context->objects[i];
        if (object->gc_marked)
        {
            object->gc_slot = kept;
            context->objects[kept++] = object;
            continue;
        }
        if (retired)
        {
            retired->objects.push_back(object);
        }
        else
        {
            delete object;
        }
        ++freed;
    }
    context->objects.resize(kept);
    strings.sweep(retired ? &retired->strings : 0);
    if (reclaimed)
    {
        *reclaimed = freed;
    }
    if (graph)
    {
        /* [GC:] Allocation debt from work done during copying/tracing remains due. */
        context->gc_allocations -= graph->debt;
        ++context->gc_background.stats.completed;
        context->gc_background.stats.detached += freed;
    }
    else
    {
        context->gc_allocations = 0;
    }
    return status;
}


/* [GC:] EN/RU: See collect.hpp. / См. collect.hpp. */
FVM_Result fvm_gc_run(FVM_Context *context, const FVM_GCGraph *graph, FVM_GCRetirement *retired,
    unsigned long *reclaimed)
{
    if (reclaimed)
    {
        *reclaimed = 0;
    }
    context->gc_collecting = true;
    FVM_Result result;
    try
    {
        result = collect(context, graph, retired, reclaimed);
    }
    catch (...)
    {
        result = FVM_OUT_OF_MEMORY;
    }
    context->gc_collecting = false;
    return result;
}
