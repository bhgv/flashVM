/* Copyright (c) 2026 bhgv
 * [GC:] EN: Transfer plans loaded while an isolated AVM2 task runs.
 * RU: Переносить планы, загруженные при выполнении изолированной задачи AVM2.
 */
#ifndef FVM_AVM2_WORKER_RETURN_HPP
#define FVM_AVM2_WORKER_RETURN_HPP
#include "worker_input.hpp"
#include "worker_plans.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Deliver pending Loader events outside worker activation before capturing its result.
 * RU: Доставить события Loader вне активации потока перед снимком результата. */
FVM_Result finish_worker_loads(FVM_Context *context, FVM_ExecutionWorkScope &work);


/* [GC:] EN: Own heap-independent code, class state and a result graph in one packet.
 * RU: Владеть независимыми от кучи кодом, состоянием классов и графом результата. */
class WorkerReturnedPlans
{
    WorkerPlans added_;   /* Exact plans appended after the launch table. */
    WorkerInput packet_;  /* Result in slot zero followed by new plan state. */

  public:


    /* EN: Prepare to append plans after count inherited entries.
     * RU: Подготовить добавление планов после count унаследованных записей. */
    explicit WorkerReturnedPlans(size_t count) : added_(count)
    {
    }


    /* [GC:] EN: Encode a rooted value and new plans. NOT_FOUND selects the ordinary result packet.
     * RU: Записать удерживаемый результат и новые планы. NOT_FOUND выбирает обычный пакет. */
    FVM_Result capture(const FVM_AVM2Movie &source, const FVM_Value &value, const WorkerPlanLookup &launch,
                       FVM_ExecutionWorkScope &work, bool use_session);


    /* [GC:] EN: Rebuild private plans beside the rooted launch identities and publish the result.
     * RU: Воссоздать закрытые планы рядом с удерживаемыми планами запуска и вернуть результат. */
    FVM_Result restore(FVM_AVM2Movie &target, const WorkerPlanLookup &launch, FVM_Value &out) const;
};
}
#endif
