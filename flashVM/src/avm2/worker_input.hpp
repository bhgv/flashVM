/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep worker arguments and captures in one graph with explicit live references.
 * RU: Хранить аргументы и захваты потока одним графом с явными живыми ссылками.
 */
#ifndef FVM_AVM2_WORKER_INPUT_HPP
#define FVM_AVM2_WORKER_INPUT_HPP
#include "../details/vector.hpp"
#include "../details/hash_table.hpp"
#include "flashvm/value.h"
#include "worker_array_graph.hpp"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


/* [GC:] EN: Find plans reached by explicit rooted inputs without exporting leases.
 * RU: Найти планы явных удерживаемых аргументов без выдачи аренд. */
FVM_Result discover_worker_plans(const FVM_AVM2Movie &movie, const fvm_detail::vector<FVM_Value> &values,
                                 FVM_ExecutionWorkScope &work, WorkerDiscoveredPlans &plans);


/* [GC:] EN: Cache portability of rooted slot graphs just during launch preparation.
 * RU: Кешировать переносимость удерживаемых слотов только при подготовке запуска. */
class WorkerSlots
{
    const FVM_AVM2Movie &movie_;                /* Verified source domain and owner. */
    FVM_ExecutionWorkScope &work_;             /* Shared launch work budget. */
    const WorkerPlanLookup *plans_;            /* Private source plan index for the launch. */
    fvm_detail::map<size_t, bool> seen_; /* Borrowed root identities until the packet is written. */

  public:


    /* EN: Prepare an empty per-launch cache. / RU: Подготовить пустой кеш запуска. */
    WorkerSlots(const FVM_AVM2Movie &movie, FVM_ExecutionWorkScope &work, const WorkerPlanLookup *plans)
        : movie_(movie), work_(work), plans_(plans)
    {
    }


    /* [GC:] EN: Decide whether a rooted slot can share the ordinary input packet.
     * RU: Определить, можно ли положить удерживаемый слот в общий пакет. */
    FVM_Result accepts(const FVM_Value &value, bool &portable);


    /* EN: Borrow the source plan index. / RU: Заимствовать номера исходных планов. */
    const WorkerPlanLookup *plans() const { return plans_; }
};


/* [GC:] EN: Own native transit records for one launch, from capture through join.
 * RU: Владеть нативными записями одного запуска от захвата до join. */
class WorkerInput
{
    unsigned char *bytes_; /* Detached packet for the existing graph decoder. */
    size_t size_;          /* Byte length of the packet. */
    void *holds_;          /* Retained local and session capabilities. */
    fvm_detail::vector<WorkerInstanceBinding> arrays_; /* Authored identities alongside the packet. */
    WorkerClassBindings classes_; /* Class identities shared by graph fields and arguments. */
    WorkerMethodBindings methods_; /* Bound methods sharing receivers with graph fields and arguments. */

    WorkerInput(const WorkerInput &);       /* Transit leases have one owner. */
    WorkerInput &operator=(const WorkerInput &);

  public:


    /* EN/RU: Prepare empty input. / Подготовить пустой пакет. */
    WorkerInput();


    /* EN: Release transit leases. Owner calls after join or failed admission.
     * RU: Освободить передаваемые ссылки. Вызывается после join или ошибки запуска. */
    ~WorkerInput();


    /* [GC:] EN: Snapshot rooted values on owner before starting the worker.
     * RU: Снять снимок удерживаемых values у владельца до запуска потока. */
    FVM_Result write(const FVM_AVM2Movie &movie, const fvm_detail::vector<FVM_Value> &values,
                     FVM_ExecutionWorkScope &work, const WorkerPlanLookup &plans, bool use_session = true);


    /* [GC:] EN: Restore the array, retaining repeated identities across the complete graph.
     * RU: Восстановить массив с сохранением повторяющихся объектов во всём графе. */
    FVM_Result read(FVM_AVM2Movie &worker, FVM_Value &out, const WorkerPlanLookup &plans,
                    bool initialize_lazy = false) const;
};
}
#endif
