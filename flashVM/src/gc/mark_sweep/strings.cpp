/* [GC:] FlashVM: traced context strings with counted allocation ranges and transactional metadata.
 */
#include "strings.hpp"
#include "../background/work.hpp"
#include "flashvm/gc.h"
#include <cstring>
#include <climits>


/* [GC:] Preserve the legacy arena policy unless the embedding application explicitly opts in. */
extern "C" FVM_Result fvm_gc_string_mode(FVM_Context *c, int mode)
{
    /* [GC:] Policy transitions are allowed only on the owning VM thread outside
     * callbacks/collection. */
    if (!c || c->destroying || c->gc_collecting || c->gc_native_depth ||
        /* [GC:] Only documented arena/traced policies may be installed. */
        (mode != FVM_GC_STRINGS_ARENA && mode != FVM_GC_STRINGS_TRACED))
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Enabling tracing does not immediately collect existing borrowed buffers. */
    c->gc_background.frame = 0;
    c->gc_strings_traced = mode == FVM_GC_STRINGS_TRACED;
    return FVM_OK;
}


/* [GC:] Query string ownership policy without allocating or running the collector. */
extern "C" FVM_Result fvm_gc_string_state(FVM_Context *c, int *out)
{ /* [GC:] Invalid contexts/outputs must not change the caller's policy snapshot. */
    if (!c || !out || c->destroying)
    {
        return FVM_INVALID_ARGUMENT;
    }
    /* [GC:] Publish the current ownership contract only after validating the context. */
    *out = c->gc_strings_traced ? FVM_GC_STRINGS_TRACED : FVM_GC_STRINGS_ARENA;
    return FVM_OK;
}


/* [GC:] EN: Reuse the worker's immutable prefix. Explicit collections and
 * tracing enabled after submission build the missing index on the owner.
 * RU: Использовать неизменяемое начало из фонового потока. При явной сборке
 * и позднем включении учёта владелец строит недостающую часть индекса. */
FVM_StringGCPlan::FVM_StringGCPlan(FVM_Context *c, const FVM_StringGCRanges *prefix,
                                     fvm_detail::vector<unsigned char> *marks)
    : context_(c), enabled_(c->gc_strings_traced), origin_(0), prefix_(prefix)
{
    if (!enabled_ || c->strings.empty())
    {
        return;
    }
    const size_t count = c->strings.size();
    origin_ = reinterpret_cast<size_t>(c->strings[0].data);
    const size_t first = prefix_ ? prefix_->size() : 0;
    if (marks)
    {
        live_.swap(*marks);
    }
    live_.resize(count);
    tail_.reserve(count - first);
    for (size_t i = first; i < count; ++i)
    {
        const FVM_ContextString &item = c->strings[i];
        const FVM_StringGCRange range = {reinterpret_cast<size_t>(item.data) - origin_, item.length, i};
        tail_.push_back(range);
    }
    fvm_gc_sort_ranges(tail_);
}


/* [GC:] EN/RU: See strings.hpp. / См. strings.hpp. */
void FVM_StringGCPlan::merge_marks(const fvm_detail::vector<unsigned char> &marks, bool preserve)
{
    if (!preserve)
    {
        reset();
    }
    for (size_t i = 0; i < live_.size() && i < marks.size(); ++i)
    {
        if (marks[i])
        {
            live_[i] = 1;
        }
    }
}


/* [GC:] Finalizer mutations require a fresh root traversal rather than retaining obsolete marks. */
void FVM_StringGCPlan::reset()
{ /* [GC:] Avoid passing a null vector pointer to memset for an empty arena. */
    if (!live_.empty())
    {
        std::memset(live_.begin(), 0, live_.size());
    }
}


/* [GC:] EN/RU: See strings.hpp. / См. strings.hpp. */
void FVM_StringGCPlan::mark(const char *text)
{
    if (!text || live_.empty())
    {
        return;
    }
    const size_t address = reinterpret_cast<size_t>(text);
    const FVM_StringIndexEntry *buffer = context_->string_allocations.get_entry(address);
    if (buffer)
    {
        if (buffer->second.index < live_.size())
        {
            live_[buffer->second.index] = 1;
        }
        return;
    }
    const size_t offset = address - origin_;
    if (!prefix_ || !fvm_gc_mark_string_range(*prefix_, offset, live_))
    {
        fvm_gc_mark_string_range(tail_, offset, live_);
    }
}


/* [GC:] EN/RU: See strings.hpp. / См. strings.hpp. */
void FVM_StringGCPlan::sweep(FVM_GCRetirement *retired)
{
    if (!enabled_ || live_.empty())
    {
        return;
    }
    const unsigned char *first = static_cast<const unsigned char *>(std::memchr(live_.begin(), 0, live_.size()));
    if (!first)
    {
        return;
    }
    context_->string_reads.forget(0);
    const size_t prefix = first - live_.begin();
    size_t kept = prefix;
    FVM_GCStringPages replacement_pages(context_->string_pages, prefix);
    for (size_t i = replacement_pages.size(); i < prefix; ++i)
    {
        const FVM_ContextString &entry = context_->strings[i];
        replacement_pages.append(entry.data, entry.length);
    }
    /* [GC:] After detaching a buffer, failure to rebuild the optional range
     * mirror cannot abort the sweep. / Отказ сборки вспомогательных страниц
     * после отсоединения буфера не прерывает освобождение. */
    for (size_t i = prefix; i < context_->strings.size(); ++i)
    {
        FVM_ContextString entry = context_->strings[i];
        if (i < live_.size() && !live_[i])
        { /* [GC:] Remove the address index before freeing memory that an allocator may reuse. */
            FVM_StringIndexEntry *node = fvm_context_detach_string(context_, entry.data, true);
            if (retired && node)
            {
                node->next = retired->string_nodes;
                retired->string_nodes = node;
            }
            else
            {
                delete[] entry.data;
                delete node;
            }
        }
        else
        { /* [GC:] Rehashing never moves map entries. / Перестройка таблицы сохраняет адреса записей. */
            *entry.slot = kept;
            context_->strings[kept++] = entry;
            replacement_pages.append(entry.data, entry.length);
        }
    }
    /* [GC:] Shrinking POD descriptors does not allocate and drops stale ownership metadata. */
    context_->strings.resize(kept);
    context_->string_pages.swap(replacement_pages);
    if (retired)
    {
        retired->string_pages.swap(replacement_pages);
    }
}
