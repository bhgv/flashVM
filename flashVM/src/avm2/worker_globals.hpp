/* Copyright (c) 2026 bhgv
 * [GC:] EN: Represent entered package slots without pointers into the owner heap.
 * RU: Представить записанные слоты пакетов без указателей в кучу владельца.
 */
#ifndef FVM_AVM2_WORKER_GLOBALS_HPP
#define FVM_AVM2_WORKER_GLOBALS_HPP /* Guard the worker package metadata. */
#include "initializer.hpp"
#include "worker_input.hpp"

namespace fvm_avm2
{


/* EN: Own ready script indices and flags parallel to the packet's global slots.
 * RU: Владеть индексами готовых скриптов и флагами слотов пакетов. */
class WorkerGlobals
{
    fvm_detail::vector<size_t> entries_;      /* Ready or initializing entries in source order. */
    fvm_detail::vector<unsigned char> flags_; /* Initialized, isolated or class alias per slot. */

  public:


    /* [GC:] EN: Append package values at launch, including a running initializer.
     * RU: Добавить значения пакетов при запуске, включая активный инициализатор. */
    FVM_Result capture(const FVM_AVM2Movie &movie, fvm_detail::vector<FVM_Value> &values,
                       WorkerSlots &slots, FVM_ExecutionWorkScope &work);


    /* [GC:] EN: Restore package slots starting at cursor without replaying initializers.
     * RU: Восстановить слоты пакетов от cursor без повтора инициализаторов. */
    FVM_Result restore(FVM_AVM2Movie &movie, FVM_Object *root, FVM_Object *packet, size_t cursor,
                       size_t limit, FVM_ExecutionWorkScope &work) const;
};
}
#endif
