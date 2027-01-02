/* [GC:] FlashVM: opt-in traced string marking, interior-view lookup and allocation-free sweep. */
#ifndef FVM_CORE_STRING_GC_HPP
#define FVM_CORE_STRING_GC_HPP /* [GC:] Guard internal string collector declarations. */
#include "../../core/runtime.hpp"
#include "../common/string_ranges.hpp"

struct FVM_GCRetirement;


/* [GC:] A per-collection plan allocates before marking and publishes reclamation only after remark.
 */
class FVM_StringGCPlan
{
    FVM_Context *context_; /* [GC:] Owning VM thread/context; never shared between interpreters. */
    bool enabled_;         /* [GC:] Captured policy; changing policy during collection is rejected. */
    size_t origin_;                       /* [GC:] Owner-only base for unsigned distances. */
    const FVM_StringGCRanges *prefix_;    /* [GC:] Borrowed until graph acceptance ends. */
    FVM_StringGCRanges tail_;             /* [GC:] Allocated since capture or all synchronous ranges. */
    fvm_detail::vector<unsigned char> live_;       /* [GC:] One mark byte per original string allocation. */

  public:


    /* [GC:] Capture allocation metadata before finalization, or allocate nothing in arena mode. */
    FVM_StringGCPlan(FVM_Context *, const FVM_StringGCRanges *,
                     fvm_detail::vector<unsigned char> *);


    /* [GC:] EN: Import worker marks for the original allocation prefix.
     * With preserve, keep previous marks as well. Newborn strings survive.
     * RU: Принять метки потока для исходного префикса. При preserve сохранить
     * предыдущие метки. Новые строки сохраняются. */
    void merge_marks(const fvm_detail::vector<unsigned char> &marks, bool preserve);


    /* [GC:] Clear string marks before initial tracing and resurrection tracing. */
    void reset();


    /* [GC:] Retain the allocation containing a reachable exact or interior string view. */
    void mark(const char *);


    /* [GC:] EN: Compact ownership indexes. Append unmarked buffers to reserved
     * retired storage, or free directly when retired is null.
     * RU: Уплотнить индексы. Добавить буферы в зарезервированный retired,
     * либо освободить сразу, если retired равен нулю. */
    void sweep(FVM_GCRetirement *retired);
};
#endif
