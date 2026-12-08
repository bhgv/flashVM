/* Copyright (c) 2026 bhgv
 * EN: Register local preview workers with the native debugger on their own context.
 * RU: Регистрировать рабочие потоки локального ролика у отладчика в их контексте.
 */
#include "player_preview_debug_state.hpp"
#include "flashvm/gc.h"
#include "flashvm/userdata.h"


/* [GC:] EN: Retire an owned registry entry during worker context teardown.
 * RU: Убрать собственную запись реестра при закрытии контекста потока. */
static void retire_worker(void *state)
{
    fvm_debug_task_detach(static_cast<FVM_DebugTask *>(state));
}


/* EN/RU: See player_preview_debug_state.hpp. / См. player_preview_debug_state.hpp. */
FVM_Result fvm_paired_debug_worker(FVM_Context *context, void *state)
{
    FVM_Object *holder = 0;
    FVM_Result result = fvm_object_create(context, &holder);
    if (result == FVM_OK)
    {
        result = fvm_gc_pin(context, holder);
    }
    if (result == FVM_OK)
    {
        FVM_DebugTask *task = fvm_debug_task_attach(static_cast<FVM_DebugTasks *>(state), context);
        if (!task)
        {
            return FVM_UNSUPPORTED;
        }
        result = fvm_userdata_attach(context, holder, task, retire_worker);
        if (result != FVM_OK)
        {
            fvm_debug_task_detach(task);
        }
    }
    return result;
}
