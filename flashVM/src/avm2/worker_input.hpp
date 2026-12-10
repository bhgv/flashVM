/* Copyright (c) 2026 bhgv
 * [GC:] EN: Keep worker arguments and captures in one graph with explicit live references.
 * RU: Хранить аргументы и захваты потока одним графом с явными живыми ссылками.
 */
#ifndef FVM_AVM2_WORKER_INPUT_HPP
#define FVM_AVM2_WORKER_INPUT_HPP
#include "../details/vector.hpp"
#include "flashvm/value.h"

struct FVM_WorkerValue; /* Detached graph or retained session record. */

namespace fvm_avm2
{


/* [GC:] EN: Own native transit records for one launch, from capture through join.
 * RU: Владеть нативными записями одного запуска от захвата до join. */
class WorkerInput
{
    struct Reference
    {
        unsigned long target;    /* Index of the placeholder in the detached array. */
        unsigned long source;    /* Index of the first occurrence of the same reference. */
        FVM_WorkerValue *record; /* One-use record, owned by the first occurrence only. */
    };

    FVM_WorkerValue *graph_;                 /* Copy of all ordinary values as a single graph. */
    fvm_detail::vector<Reference> refs_;     /* Reference slots in ascending array order. */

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
    FVM_Result write(FVM_Context *owner, const fvm_detail::vector<FVM_Value> &values);


    /* [GC:] EN: Restore the array and bind each live reference once in the worker.
     * RU: Восстановить массив и один раз подключить каждую живую ссылку в потоке. */
    FVM_Result read(FVM_Context *worker, FVM_Value &out) const;
};
}
#endif
