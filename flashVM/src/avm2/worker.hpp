/* Copyright (c) 2026 bhgv
 * [GC:] EN: Start a copied AVM2 call on the standard native worker.
 * RU: Запустить копию вызова AVM2 в стандартном нативном потоке.
 */
#ifndef FVM_AVM2_WORKER_HPP
#define FVM_AVM2_WORKER_HPP
#include "../standard/async_worker.h"

namespace fvm_avm2
{


/* [GC:] EN: Capture a rooted function and arguments on owner. Setup owns the
 * detached program through join. The worker creates its own context and code.
 * RU: Снять снимок удерживаемой функции и аргументов у владельца. Настройка
 * владеет программой до join. Поток создаёт свой контекст и код. */
FVM_Result run_worker(FVM_Context *owner, const FVM_Config *config, FVM_Object *function,
                      unsigned int count, const FVM_Value *args, FVM_AsyncWorkerSetup *setup,
                      FVM_Object &task, FVM_Worker **out);


/* [GC:] EN: Restore a completed task's detached value using its exact owner domains.
 * RU: Восстановить отделённое значение завершённой задачи в точных доменах владельца. */
FVM_Result read_worker_result(FVM_Object &task, const FVM_WorkerValue *record, FVM_Value &out);


/* [GC:] EN: Drop launch-domain roots when the completed task has no object packet to restore.
 * RU: Снять корни доменов запуска, когда завершённой задаче нечего восстанавливать. */
void release_worker_domains(FVM_Object &task);
}
#endif
