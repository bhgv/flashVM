/* Copyright (c) 2026 bhgv
 * [GC:] EN: Publish decimal slot and scope ordinals into persistent GC reference pages.
 * RU: Публиковать номера слотов и областей видимости в страницах ссылок GC.
 */
#include "domain_references.hpp"
#include "initializer.hpp"

namespace fvm_avm2
{


/* [GC:] EN/RU: See domain_references.hpp. / См. domain_references.hpp. */
void store_script_value(FVM_AVM2Movie &movie, size_t entry, size_t position, const FVM_Value &value)
{
    Entry &script = movie.entries[entry];
    const size_t key = position ? movie.entries.size() + script.slots + position - 1 : entry;
    fvm_gc_store_ref(movie.live_references, key, script.state.values[position], value);
}


/* [GC:] EN/RU: See domain_references.hpp. / См. domain_references.hpp. */
void store_class_scope(FVM_AVM2Movie &movie, size_t klass, size_t position, const FVM_Value &value)
{
    const size_t first = movie.entries.size() + movie.slots.size() + klass * FVM_AVM2_CLASS_SCOPES;
    fvm_gc_store_ref(movie.live_references, first + position, movie.classes[klass].scope[position], value);
}


/* [GC:] EN/RU: See domain_references.hpp. / См. domain_references.hpp. */
void clear_class_scopes(FVM_AVM2Movie &movie, size_t klass)
{
    fvm_detail::vector<FVM_Value> &scope = movie.classes[klass].scope;
    FVM_Value undefined;
    fvm_value_undefined(&undefined);
    for (size_t i = 0; i < scope.size(); ++i)
    {
        store_class_scope(movie, klass, i, undefined);
    }
    fvm_detail::vector<FVM_Value> empty;
    scope.swap(empty);
}
}
