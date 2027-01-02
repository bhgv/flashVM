/* Copyright (c) 2026 bhgv
 * [GC:] EN: Prepare replacement descriptors for a certified graph.
 * RU: Подготовить новые таблицы для графа с действующим допуском.
 */
#ifndef FVM_GC_REPLACEMENT_HPP
#define FVM_GC_REPLACEMENT_HPP /* Private data moved between the GC worker and owner. */
#include "work.hpp"
#include "../../details/hash_table.hpp"


/* [GC:] EN: Own only descriptor storage. Both the old and new tables can be
 * destroyed without dereferencing any objects, buffers or the context.
 * RU: Владеть только таблицами. Старую и новую таблицы можно удалить без
 * обращения к объектам, буферам и контексту. */
struct FVM_GCReplacement
{
    fvm_detail::vector<FVM_Object *> objects;     /* Packed live object pointers, in original heap order. */
    FVM_GCHeapPages object_pages;                  /* Immutable heap handles and stable identities. */
    FVM_GCStringPages string_pages;               /* Immutable range prefix in the same order. */
    fvm_detail::vector<FVM_ContextString> strings; /* Packed owned string descriptors. */
    fvm_detail::map<size_t, size_t> string_allocations; /* Buffer address to position in strings. */
};


/* [GC:] EN: Build replacement tables and a draft batch from graph and its live
 * bits. If a candidate needs an owner callback, leave the regular result intact.
 * RU: Подготовить таблицы и черновой пакет из graph и меток живости. Если
 * кандидату нужен колбэк владельца, оставить обычный результат. */
void fvm_gc_prepare_replacement(FVM_GCGraph &graph, const fvm_detail::vector<unsigned char> &live,
                                const fvm_detail::vector<unsigned char> &string_live);


/* [GC:] EN: Move the prepared tables into context and append its bounded
 * newborn tail. The batch takes ownership of all displaced descriptors.
 * RU: Передать подготовленные таблицы context, дописав ограниченный хвост
 * новых объектов. Старые таблицы переходят во владение batch. */
void fvm_gc_install_replacement(FVM_Context *context, const FVM_GCGraph &graph, FVM_GCRetirement &batch);
#endif
