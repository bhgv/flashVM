/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep worker arguments and captures in one graph with explicit live references.
 * RU: Хранить аргументы и захваты потока одним графом с явными живыми ссылками.
 */
#ifndef FVM_AVM2_WORKER_INPUT_HPP
#define FVM_AVM2_WORKER_INPUT_HPP
#include "../details/vector.hpp"
#include "flashvm/value.h"

struct FVM_WorkerValue; /* Detached graph or retained session record. */
class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


/* [GC:] EN: Own native transit records for one launch, from capture through join.
 * RU: Владеть нативными записями одного запуска от захвата до join. */
class WorkerInput
{
    FVM_WorkerValue *graph_; /* One detached graph with retained leases at any depth. */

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
    FVM_Result write(FVM_Context *owner, const fvm_detail::vector<FVM_Value> &values, FVM_ExecutionWorkScope &work);


    /* [GC:] EN: Restore the array, retaining repeated identities across the complete graph.
     * RU: Восстановить массив с сохранением повторяющихся объектов во всём графе. */
    FVM_Result read(FVM_Context *worker, FVM_Value &out) const;
};
}
#endif
