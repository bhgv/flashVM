/* Copyright (c) 2026 bhgv
 * [GC:] EN: Validate reachability, run finalizers and unlink collectible storage.
 * RU: Проверка достижимости, финализация и отсоединение памяти.
 */
#include "../../core/sampler_state.hpp"
#include "collect.hpp"
#include "owner_phases.hpp"
#include "strings.hpp"
#include "../background/work.hpp"
#include "../common/edges.hpp"
#include "../common/finalizer.hpp"
#include "../common/leaf_release.hpp"
#include "../common/weak_object.hpp"
#include "flashvm/metamethod.h"
#include "flashvm/gc.h"
#include <new>


/* [GC:] EN: The pending stack contains only this owner's objects.
 * RU: В рабочем стеке только объекты текущего владельца. */
struct LiveTrace
{
    FVM_Context *context;                      /* Borrowed throughout this safe point. */
    FVM_StringGCPlan *strings;                  /* Borrowed optional string ownership plan. */
    const FVM_GCGraph *graph;                   /* Borrowed worker reasoning for kept rows. */
    size_t row;                                /* Current kept row in the sampled heap. */
    size_t published_row;                      /* First version at or after the last checked row. */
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


/* [GC:] EN: A kept row whose published pages are unchanged was already
 * traversed. Its object targets are kept and its string targets are marked.
 * RU: Удерживаемая запись с прежними страницами уже обойдена. Её объекты
 * сохранены, а её строки помечены. */
static bool already_traced(void *data, const FVM_GCReferencePages &pages)
{
    LiveTrace &trace = *static_cast<LiveTrace *>(data);
    const fvm_detail::vector<FVM_GCPublishedRow> &published = trace.graph->published;
    if (trace.row > trace.graph->count)
    {
        return false;
    }
    const size_t count = published.size();
    size_t &first = trace.published_row;
    while (first < count && published[first].row < trace.row)
    {
        ++first;
    }
    for (size_t i = first; i < count && published[i].row == trace.row; ++i)
    {
        const FVM_GCPublishedRow &item = published[i];
        if ((!trace.context->gc_strings_traced || item.strings_covered) && pages.same_version(item.pages))
        {
            ++trace.context->gc_background.stats.reused_versions;
            return true;
        }
    }
    return false;
}


/* [GC:] EN: Start with the worker's kept slots and the newborn tail. A
 * resource callback remark keeps rescued candidates from the previous pass.
 * Those candidates are walked in full since the worker never traced them.
 * RU: Начать с сохранённых потоком и новых объектов. После колбэка ресурса
 * сохранить спасённых кандидатов прошлого прохода. Они обходятся полностью,
 * поскольку фоновый поток их не обошёл. */
static void mark_kept(FVM_Context *context, const FVM_GCGraph &graph, LiveTrace &trace,
                      const FVM_GCVisitor &visitor, size_t newborn, bool preserve)
{
    FVM_GCVisitor checked = visitor;
    if (!graph.published.empty())
    {
        checked.version = already_traced;
    }
    const size_t count = context->objects.size();
    for (size_t i = preserve ? newborn : 0; i < count; ++i)
    {
        context->objects[i]->gc_marked = true;
    }
    if (!preserve)
    {
        for (size_t i = 0; i < graph.candidates.size(); ++i)
        {
            context->objects[graph.candidates[i]]->gc_marked = false;
        }
    }
    size_t kept = 0;
    for (size_t i = 0; i < graph.candidates.size(); ++i)
    {
        const size_t candidate = graph.candidates[i];
        for (; kept < candidate; ++kept)
        {
            trace.row = kept;
            fvm_gc_visit_edges(context->objects[kept], checked);
        }
        FVM_Object *object = context->objects[candidate];
        if (preserve && object->gc_marked)
        {
            fvm_gc_visit_edges(object, visitor);
        }
        ++kept;
    }
    for (; kept < count; ++kept)
    {
        trace.row = kept;
        fvm_gc_visit_edges(context->objects[kept], checked);
    }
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
    trace.graph = graph;
    trace.published_row = 0;
    const FVM_GCVisitor visitor = {&trace, mark_object, context->gc_strings_traced ? mark_string : 0, 0};
    if (graph)
    {
        mark_kept(context, *graph, trace, visitor, newborn, preserve);
        for (size_t i = 0; i < graph->candidates.size(); ++i)
        {
            FVM_Object *object = context->objects[graph->candidates[i]];
            if (object->gc_pins)
            {
                mark_object(&trace, object);
            }
        }
    }
    else
    {
        for (size_t i = 0; i < context->objects.size(); ++i)
        {
            FVM_Object *object = context->objects[i];
            if (!preserve)
            {
                object->gc_marked = false;
            }
            if (object->gc_marked)
            {
                trace.pending.push_back(object);
            }
            else if (i >= newborn || object->gc_pins)
            {
                mark_object(&trace, object);
            }
        }
    }
    FVM_GCVisitor roots = visitor;
    if (graph && !graph->published.empty())
    {
        trace.row = graph->count;
        roots.version = already_traced;
    }
    fvm_gc_visit_roots(context, roots);
    while (!trace.pending.empty())
    {
        FVM_Object *object = trace.pending.back();
        trace.pending.pop_back();
        fvm_gc_visit_edges(object, visitor);
    }
}


/* [GC:] EN: Consume the sampled allocation debt, keeping later work due.
 * RU: Списать долг на момент снимка, сохранив более новые выделения. */
static void finish_background_pass(FVM_Context *context, const FVM_GCGraph &graph, unsigned long detached)
{
    context->gc_allocations -= graph.debt;
    ++context->gc_background.stats.completed;
    context->gc_background.stats.detached += detached;
}


/* [GC:] EN: Check whether all unreachable candidates can keep their payload
 * attached until retirement. Mixed batches must clear each resource in order.
 * RU: Проверить, могут ли все недостижимые кандидаты сохранить ресурс до
 * фонового освобождения. Смешанные пакеты отсоединяют ресурсы по порядку. */
static bool defer_resources(const FVM_Context &context, const FVM_GCGraph &graph)
{
    for (size_t i = 0; i < graph.candidates.size(); ++i)
    {
        const FVM_Object *object = context.objects[graph.candidates[i]];
        if (!object->gc_marked && !fvm_gc_leaf_release(*object))
        {
            return false;
        }
    }
    return true;
}


/* [GC:] EN: Remove an audited payload from its shell at the usual position
 * in a mixed callback batch. The worker owns it even if the shell is revived.
 * Return false on allocation failure, leaving the ordinary release available.
 * RU: Отсоединить проверенный ресурс в прежней позиции очереди колбэков.
 * Ресурс принадлежит потоку освобождения даже при воскрешении оболочки.
 * При нехватке памяти оставить ресурс для штатного освобождения. */
static bool defer_payload(FVM_GCRetirement &retired, FVM_Object &object)
{
    if (!object.release_resource)
    {
        return true;
    }
    try
    {
        const FVM_GCResourceRelease release = {object.release_resource, object.resource};
        retired.releases.push_back(release);
    }
    catch (const std::bad_alloc &)
    {
        return false;
    }
    object.release_resource = 0;
    object.resource = 0;
    return true;
}


/* [GC:] EN: Keep the heap intact and request a new trace after a callback
 * can publish references. An interactive collection may do this once after
 * finalizers and once after resource callbacks. A continuing allocation or
 * callback stream must still make progress after two additional traces.
 * RU: Сохранить кучу и запросить новый обход после колбэка, который может
 * опубликовать ссылки. Оконная сборка может сделать это после финализации
 * и после освобождения. После двух запросов сборка обязана продвинуться. */
static bool defer_remark(FVM_Context &context, FVM_GCGraph *graph, FVM_GCRetirement *retired)
{
    FVM_GCBackground &background = context.gc_background;
    if (!graph || !retired || !background.defer_remarks || !background.wake ||
        context.gc_mode == FVM_GC_SUSPENDED || graph->remark_depth == 2)
    {
        return false;
    }
    size_t kept = 0;
    for (size_t i = 0; i < graph->candidates.size(); ++i)
    {
        const size_t slot = graph->candidates[i];
        if (!context.objects[slot]->gc_marked)
        {
            graph->candidates[kept++] = slot;
        }
    }
    graph->candidates.resize(kept);
    graph->candidates.swap(background.remark_slots);
    background.remark_depth = graph->remark_depth + 1;
    return true;
}


/* [GC:] EN: Run callbacks and compact the owner table. Reserve the retirement
 * batch before callbacks. A background remark only extends the retained set,
 * so a candidate made unreachable by a finalizer waits until the next pass.
 * RU: Вызвать колбэки и уплотнить таблицу владельца. Зарезервировать пакет до
 * колбэков. Фоновая перемаркировка только расширяет множество живых, поэтому
 * объект, отсоединённый финализатором, ждёт следующего прохода. */
static FVM_Result collect(FVM_Context *context, FVM_GCGraph *graph, FVM_GCRetirement *retired,
    unsigned long *reclaimed)
{
    const size_t original_count = context->objects.size();
    const unsigned long reused_before = context->gc_background.stats.reused_versions;
    if (graph && graph->candidates.empty() && (!context->gc_strings_traced || context->strings.empty() ||
        (graph->all_strings_live && graph->string_count == context->strings.size())))
    {
        finish_background_pass(context, *graph, 0);
        return FVM_OK;
    }
    if (graph)
    {
        ++context->gc_background.stats.validation_passes;
    }
    const size_t slots = graph ? graph->candidates.size() : original_count;
    FVM_GCOwnerPhases phases(graph != 0);
    FVM_StringGCPlan strings(context, graph ? &graph->ranges : 0, graph ? &graph->string_marks : 0);
    phases.done(FVM_GCOwnerPhases::StringIndex);
    mark_live(context, strings, original_count, graph, false);
    if (retired)
    {
        retired->objects.reserve(slots);
        if (context->gc_strings_traced)
        {
            retired->strings.reserve(context->strings.size());
        }
    }
    phases.done(FVM_GCOwnerPhases::Validate);

    FVM_Result status = FVM_OK;
    bool remark = false;
    for (size_t i = 0; i < slots; ++i)
    {
        FVM_Object *object = context->objects[graph ? graph->candidates[i] : i];
        if (!object->gc_marked)
        {
            FVM_Result result = fvm_gc_finalize(context, object, &remark);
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
        if (defer_remark(*context, graph, retired))
        {
            phases.done(FVM_GCOwnerPhases::Finalize);
            phases.report(original_count, slots, true, false,
                context->gc_background.stats.reused_versions - reused_before, 0,
                context->gc_background.remark_depth);
            return status;
        }
        if (!graph)
        {
            strings.reset();
        }
        mark_live(context, strings, original_count, graph, graph != 0);
    }
    phases.done(FVM_GCOwnerPhases::Finalize);

    bool release_can_publish = false;
    const bool deferred = graph && retired && defer_resources(*context, *graph);
    size_t first_dead = context->objects.size();
    for (size_t i = 0; i < (graph ? slots : context->objects.size()); ++i)
    {
        const size_t slot = graph ? graph->candidates[i] : i;
        FVM_Object *object = context->objects[slot];
        if (!object->gc_marked)
        {
            if (slot < first_dead)
            {
                first_dead = slot;
            }
            /* [GC:] EN: Audited built-in destructors release only private
             * storage. Keep the extra trace for arbitrary callbacks, including
             * mixed retirement batches.
             * RU: Проверенные деструкторы освобождают только частное
             * хранилище. Сохранить повторный обход для прочих
             * обработчиков, включая смешанные пакеты. */
            if (!deferred)
            {
                const bool audited = fvm_gc_leaf_release(*object);
                if (graph && retired && audited && defer_payload(*retired, *object))
                {
                    continue;
                }
                if (!audited)
                {
                    release_can_publish = true;
                }
                const FVM_Result result = fvm_release_object_resource(context, object);
                if (status == FVM_OK)
                {
                    status = result;
                }
            }
        }
    }
    phases.done(FVM_GCOwnerPhases::Release);
    if (release_can_publish)
    {
        if (defer_remark(*context, graph, retired))
        {
            phases.report(original_count, slots, remark, true,
                context->gc_background.stats.reused_versions - reused_before, retired->releases.size(),
                context->gc_background.remark_depth);
            return status;
        }
        /* [GC:] Resource callbacks can publish new edges to released shells. */
        mark_live(context, strings, original_count, graph, true);
    }
    phases.done(FVM_GCOwnerPhases::Remark);

    FVM_WeakObjectRef::sweep(*context);
    if (!context->objects.empty() && context->objects.back()->gc_slot != context->objects.size() - 1)
    {
        /* [GC:] Exact publication kept the old identities. A regular pass can
         * rebase them while compacting. / При штатном проходе уплотнить номера. */
        first_dead = 0;
    }
    unsigned long freed = 0;
    size_t kept = first_dead;
    for (size_t i = first_dead; i < context->objects.size(); ++i)
    {
        FVM_Object *object = context->objects[i];
        if (object->gc_marked)
        {
            object->gc_slot = kept;
            if (kept != i)
            {
                context->objects[kept] = object;
            }
            ++kept;
            continue;
        }
        if (context->avm2_sampler)
        {
            fvm_sampler_release(*context, *object);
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
    phases.done(FVM_GCOwnerPhases::Sweep);
    strings.sweep(retired ? &retired->strings : 0);
    phases.done(FVM_GCOwnerPhases::StringSweep);
    phases.report(original_count, slots, remark, release_can_publish,
        context->gc_background.stats.reused_versions - reused_before, retired ? retired->releases.size() : 0, 0);
    if (reclaimed)
    {
        *reclaimed = freed;
    }
    if (graph)
    {
        finish_background_pass(context, *graph, freed);
    }
    else
    {
        context->gc_allocations = 0;
    }
    return status;
}


/* [GC:] EN/RU: See collect.hpp. / См. collect.hpp. */
FVM_Result fvm_gc_run(FVM_Context *context, FVM_GCGraph *graph, FVM_GCRetirement *retired,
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
