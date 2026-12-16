/* Copyright (c) 2026 bhgv
 * [GC:] EN: Translate private worker plan ordinals into exact rooted domain identities.
 * RU: Сопоставлять закрытые номера планов потока с точными удерживаемыми доменами.
 */
#ifndef FVM_AVM2_WORKER_PLAN_LOOKUP_HPP
#define FVM_AVM2_WORKER_PLAN_LOOKUP_HPP
#include "../details/hash_table.hpp"
#include "../details/vector.hpp"
#include "flashvm/value.h"

struct FVM_AVM2Movie; /* Verified plan owned by an AVM2 domain resource. */

namespace fvm_avm2
{


/* [GC:] EN: Borrow plans while the caller roots the indexed domain table.
 * RU: Заимствовать планы, пока вызывающий удерживает индексированную таблицу доменов. */
class WorkerPlanLookup
{
    fvm_detail::vector<FVM_AVM2Movie *> plans_; /* Rooted by the caller's managed table. */
    fvm_detail::map<size_t, size_t> indices_;    /* Exact local identity to launch ordinal. */

  public:


    /* [GC:] EN: Build a lookup of the rooted table's consecutive domain entries.
     * RU: Построить поиск по последовательным записям доменов удерживаемой таблицы. */
    FVM_Result read(const FVM_Object &table);


    /* [GC:] EN: Add a rooted plan at the next ordinal. Return false for a duplicate.
     * RU: Добавить удерживаемый план под следующим номером. Для повтора вернуть false. */
    bool append(FVM_AVM2Movie &plan);


    /* EN: Return the launch ordinal of plan, or NO_SLOT when absent.
     * RU: Вернуть номер plan при запуске либо NO_SLOT, если плана нет. */
    size_t index(const FVM_AVM2Movie *plan) const;


    /* EN: Borrow the verified plan at ordinal, or null if out of range.
     * RU: Заимствовать проверенный план с номером ordinal либо вернуть null вне диапазона. */
    FVM_AVM2Movie *at(size_t ordinal) const;


    /* EN: Count the consecutive plan entries. / RU: Вернуть число последовательных планов. */
    size_t size() const { return plans_.size(); }
};
}
#endif
