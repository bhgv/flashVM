/* Copyright (c) 2026 bhgv
 * EN: Common owner-thread preparation and execution work adapters for PBJ.
 * RU: Общие адаптеры учёта подготовки и исполнения PBJ в потоке владельца.
 */
#ifndef FVM_CORE_PBJ_WORK_HPP
#define FVM_CORE_PBJ_WORK_HPP
#include "execution_work_scope.hpp"
#include "flashvm/pbj.h"


/* EN: Borrow an active work scope via opaque; charge one visited record or
 * preparation operation. Return its refusal without changing the VM stack.
 * RU: Заимствовать активный scope через opaque; учесть одну посещённую
 * запись или команду подготовки. Вернуть отказ без изменения стека VM. */
inline FVM_Result fvm_pbj_owner_prepare(void *opaque, FVM_PbjPrepareStage, size_t, size_t)
{
    return static_cast<FVM_ExecutionWorkScope *>(opaque)->step();
}


/* EN: Charge one sample plus the admitted operation count (an upper bound,
 * even for skipped branches). The borrowed scope is owner-thread-only;
 * each step retains the normal periodic worker cancellation check.
 * RU: Учесть отсчёт и число допущенных команд (верхняя оценка, даже при
 * пропуске ветвей). Заимствованный scope только у владельца; каждый шаг
 * сохраняет обычную периодическую проверку остановки потока. */
inline FVM_Result fvm_pbj_owner_sample(void *opaque, size_t operations)
{
    FVM_ExecutionWorkScope &work = *static_cast<FVM_ExecutionWorkScope *>(opaque);
    FVM_Result status = work.step();
    for (size_t i = 0; status == FVM_OK && i < operations; ++i)
    {
        status = work.step();
    }
    return status;
}
#endif
