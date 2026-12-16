/* Copyright (c) 2026 bhgv
 * [GC:] EN: Snapshot and rebuild the ordered application plans of an AVM2 task.
 * RU: Снимать снимок и воссоздавать упорядоченные планы приложений задачи AVM2.
 */
#ifndef FVM_AVM2_WORKER_PLANS_HPP
#define FVM_AVM2_WORKER_PLANS_HPP
#include "worker_classes.hpp"
#include "worker_globals.hpp"

namespace fvm_avm2
{


/* EN: Keep the sending heap's scope and plan ordinals while planning a snapshot.
 * RU: Хранить номера областей и планов отправителя при подготовке снимка. */
struct WorkerSourceGroups
{
    fvm_detail::map<size_t, size_t> scopes; /* Source facade identity to group ordinal. */
    fvm_detail::map<size_t, size_t> plans;  /* Source plan identity to its exact ordinal. */
};


/* EN: Reference an earlier plan in another group's ordered definition search.
 * RU: Добавить ранее учтённый план в упорядоченный поиск другой области. */
struct WorkerPlanReference
{
    size_t group;       /* Group receiving the borrowed plan. */
    size_t plan;        /* Exact plan ordinal already available for linking. */
    size_t before;      /* Count of owned images before this reference. */
};


/* [GC:] EN: Own heap-independent code and scope metadata until worker join.
 * RU: Владеть независимым от кучи кодом и метаданными областей до join. */
class WorkerPlans
{
    struct Image;
    fvm_detail::vector<Image *> images_; /* One owned code/state image per launch ordinal. */
    fvm_detail::vector<size_t> parents_;  /* Parent ordinal or NO_SLOT for each independent scope. */
    fvm_detail::vector<WorkerPlanReference> references_; /* Borrowed definitions in registration order. */
    size_t first_;                       /* Number of existing plans before the new images. */
    size_t entry_;                       /* Launch ordinal of the entry function's plan. */

    WorkerPlans(const WorkerPlans &);              /* Code and snapshots have one owner. */
    WorkerPlans &operator=(const WorkerPlans &);   /* Code and snapshots have one owner. */

  public:


    /* EN: Prepare an empty snapshot. / RU: Подготовить пустой снимок. */
    explicit WorkerPlans(size_t first = 0);


    /* EN: Release native images after join. / RU: Освободить нативные образы после join. */
    ~WorkerPlans();


    /* [GC:] EN: Append source and its visible groups in parent-first order. The first call selects the entry.
     * The owner-side table roots the exact domains, including across later calls.
     * RU: Добавить source и видимые группы в порядке от предка к потомку. Первый вызов задаёт точку входа.
     * Таблица владельца удерживает точные домены и при последующих вызовах. */
    FVM_Result capture_code(const FVM_AVM2Movie &source, FVM_Object &table, WorkerSourceGroups &known,
                            size_t &limit, FVM_ExecutionWorkScope &work, const WorkerPlanLookup *existing = 0,
                            unsigned int depth = 0);


    /* [GC:] EN: Append initialized class and global values to the common rooted packet.
     * RU: Добавить инициализированные классы и глобальные значения в общий удерживаемый пакет. */
    FVM_Result capture_state(const WorkerPlanLookup &plans, fvm_detail::vector<FVM_Value> &values,
                             WorkerSlots &slots, FVM_ExecutionWorkScope &work);


    /* [GC:] EN: Prepare private domains in table and charge their verified code against available.
     * RU: Подготовить закрытые домены в table и вычесть их проверенный код из available. */
    FVM_Result restore_code(FVM_Object &table, size_t &available, FVM_ExecutionWorkScope &work) const;


    /* [GC:] EN: Allocate class identities before restoring the shared packet graph.
     * RU: Выделить идентификаторы классов до восстановления общего графа пакета. */
    FVM_Result allocate(const WorkerPlanLookup &plans, size_t &available) const;


    /* [GC:] EN: Fill globals and class scopes from the rooted packet without rerunning initializers.
     * RU: Заполнить глобальные значения и области классов из удерживаемого пакета без повторной инициализации. */
    FVM_Result restore_state(const WorkerPlanLookup &plans, FVM_Object &packet, size_t &available,
                             FVM_ExecutionWorkScope &work) const;


    /* EN: Resolve the callable's plan using the receiving heap's exact table.
     * RU: Найти план функции по точной таблице принимающей кучи. */
    FVM_AVM2Movie *entry(const WorkerPlanLookup &plans) const;
};
}
#endif
