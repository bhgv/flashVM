/* [GC:] FlashVM: traced context strings with counted allocation ranges and transactional metadata.
 */
#include "strings.hpp"
#include "flashvm/gc.h"
#include <cstdlib>
#include <cstring>
#include <climits>


/* [GC:] Compare flat allocation addresses without subtraction overflow or pointer ordering UB. */
static int compare_string_ranges(const void *left, const void *right)
{ /* [GC:] Read only copied allocation metadata; no callbacks or string bytes are accessed. */
    size_t a = ((const FVM_StringGCRange *)left)->offset;
    size_t b = ((const FVM_StringGCRange *)right)->offset;
    return a < b ? -1 : a > b ? 1 : 0;
}


/* [GC:] EN/RU: See string_ranges.hpp. / См. string_ranges.hpp. */
void fvm_gc_sort_ranges(FVM_StringGCRanges &ranges)
{
    if (ranges.size() > 1)
    {
        std::qsort(ranges.begin(), ranges.size(), sizeof(FVM_StringGCRange), compare_string_ranges);
    }
}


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
FVM_StringGCPlan::FVM_StringGCPlan(FVM_Context *c, const FVM_StringGCRanges *prefix)
    : context_(c), enabled_(c->gc_strings_traced), origin_(0), prefix_(prefix)
{
    if (!enabled_ || c->strings.empty())
    {
        return;
    }
    const size_t count = c->strings.size();
    origin_ = reinterpret_cast<size_t>(c->strings[0].data);
    const size_t first = prefix_ ? prefix_->size() : 0;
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


/* [GC:] Finalizer mutations require a fresh root traversal rather than retaining obsolete marks. */
void FVM_StringGCPlan::reset()
{ /* [GC:] Avoid passing a null vector pointer to memset for an empty arena. */
    if (!live_.empty())
    {
        std::memset(live_.begin(), 0, live_.size());
    }
}


/* [GC:] EN: Find an exact or interior view including the trailing NUL,
 * without dereferencing any string. Search each disjoint index separately.
 * RU: Найти начало строки или часть вплоть до завершающего нуля, не читая
 * саму строку. Поиск выполняется отдельно в двух частях индекса. */
static bool mark_view(const FVM_StringGCRanges &ranges, size_t offset, fvm_detail::vector<unsigned char> &live)
{
    size_t low = 0, high = ranges.size();
    while (low < high)
    {
        const size_t middle = low + (high - low) / 2;
        if (ranges[middle].offset <= offset)
        {
            low = middle + 1;
        }
        else
        {
            high = middle;
        }
    }
    if (low && offset - ranges[low - 1].offset <= ranges[low - 1].length)
    {
        live[ranges[low - 1].index] = 1;
        return true;
    }
    return false;
}


/* [GC:] EN/RU: See strings.hpp. / См. strings.hpp. */
void FVM_StringGCPlan::mark(const char *text)
{
    if (!text || live_.empty())
    {
        return;
    }
    const size_t offset = reinterpret_cast<size_t>(text) - origin_;
    if (!prefix_ || !mark_view(*prefix_, offset, live_))
    {
        mark_view(tail_, offset, live_);
    }
}


/* [GC:] Reclaim only original unmarked strings; finalizer-created buffers survive this collection.
 */
void FVM_StringGCPlan::sweep(fvm_detail::vector<char *> *retired)
{ /* [GC:] Arena mode continues retaining every buffer until context destruction. */
    if (!enabled_)
    {
        return;
    }
    context_->string_reads.forget(0);
    size_t kept = 0;
    /* [GC:] No allocation or callback is allowed once irreversible buffer release starts. */
    for (size_t i = 0; i < context_->strings.size(); ++i)
    {
        FVM_ContextString entry = context_->strings[i];
        size_t address = reinterpret_cast<size_t>(entry.data);
        if (i < live_.size() && !live_[i])
        { /* [GC:] Remove the address index before freeing memory that an allocator may reuse. */
            fvm_context_forget_string(context_, entry.data, true);
            if (retired)
            {
                retired->push_back(entry.data);
            }
            else
            {
                delete[] entry.data;
            }
        }
        else
        { /* [GC:] Update an existing map entry without insertion, allocation or rehashing. */
            context_->string_allocations.find(address)->second = kept;
            context_->strings[kept++] = entry;
        }
    }
    /* [GC:] Shrinking POD descriptors does not allocate and drops stale ownership metadata. */
    context_->strings.resize(kept);
}
