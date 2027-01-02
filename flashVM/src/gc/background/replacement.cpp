/* Copyright (c) 2026 bhgv
 * [GC:] EN: Build heap tables without reading the owners' mutable storage.
 * RU: Подготовить таблицы кучи без доступа к изменяемому состоянию владельца.
 */
#include "replacement.hpp"
#include "../../core/runtime.hpp"
#include <memory>


/* [GC:] EN/RU: See work.hpp. / См. work.hpp. */
FVM_GCRetirement::~FVM_GCRetirement()
{
    delete replacement;
    while (snapshot)
    {
        FVM_GCGraph *next = snapshot->next;
        delete snapshot;
        snapshot = next;
    }
}


/* [GC:] EN/RU: See replacement.hpp. / См. replacement.hpp. */
void fvm_gc_prepare_replacement(FVM_GCGraph &graph, const fvm_detail::vector<unsigned char> &live,
                                const fvm_detail::vector<unsigned char> &string_live)
{
    if (!graph.exact || !graph.allow_replacement)
    {
        graph.exact = false;
        return;
    }
    for (size_t i = 0; i < graph.candidates.size(); ++i)
    {
        if (graph.callbacks[graph.candidates[i]])
        {
            graph.exact = false;
            return;
        }
    }
    size_t kept_strings = 0;
    for (size_t i = 0; i < string_live.size(); ++i)
    {
        kept_strings += string_live[i] != 0;
    }
    if (graph.candidates.empty() && kept_strings == string_live.size())
    {
        return;
    }
    std::auto_ptr<FVM_GCRetirement> batch(new FVM_GCRetirement);
    batch->replacement = new FVM_GCReplacement;
    if (!graph.candidates.empty())
    {
        batch->objects.reserve(graph.candidates.size());
        batch->replacement->objects.reserve(graph.count - graph.candidates.size() + FVM_GC_EXACT_TAIL_LIMIT);
        for (size_t i = 0; i < graph.count; ++i)
        {
            if (live[i])
            {
                batch->replacement->objects.push_back(graph.heap[i]);
                batch->replacement->object_pages.append(graph.heap[i], graph.identities.empty() ? i : graph.identities[i]);
            }
            else
            {
                batch->objects.push_back(graph.heap[i]);
            }
        }
    }
    if (kept_strings != string_live.size())
    {
        batch->strings.reserve(string_live.size() - kept_strings);
        batch->replacement->strings.reserve(kept_strings);
        for (size_t i = 0; i < string_live.size(); ++i)
        {
            const FVM_ContextString &item = graph.strings[i];
            if (string_live[i])
            {
                size_t &slot = batch->replacement->string_allocations.insert(
                    reinterpret_cast<size_t>(item.data), item.length, batch->replacement->strings.size());
                FVM_ContextString replacement = item;
                replacement.slot = &slot;
                batch->replacement->strings.push_back(replacement);
                batch->replacement->string_pages.append(item.data, item.length);
            }
            else
            {
                batch->strings.push_back(item.data);
            }
        }
    }
    graph.retirement = batch.release();
}


/* [GC:] EN/RU: See replacement.hpp. / См. replacement.hpp. */
void fvm_gc_install_replacement(FVM_Context *context, const FVM_GCGraph &graph, FVM_GCRetirement &batch)
{
    FVM_GCReplacement &replacement = *batch.replacement;
    if (!batch.objects.empty())
    {
        for (size_t i = graph.count; i < context->objects.size(); ++i)
        {
            FVM_Object *object = context->objects[i];
            replacement.objects.push_back(object);
            replacement.object_pages.append(object, object->gc_slot);
        }
        context->objects.swap(replacement.objects);
        context->object_pages.swap(replacement.object_pages);
    }
    if (!batch.strings.empty())
    {
        context->string_pages.swap(replacement.string_pages);
        context->strings.swap(replacement.strings);
        context->string_allocations.swap(replacement.string_allocations);
        context->string_reads.forget(0);
    }
}
