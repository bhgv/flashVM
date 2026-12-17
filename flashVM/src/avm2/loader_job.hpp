/* Copyright (c) 2026 bhgv
 * [GC:] EN: Advance one deferred Loader operation and retire its owned source.
 * RU: Продвинуть один отложенный запрос Loader и освободить его источник.
 */
#ifndef FVM_AVM2_LOADER_JOB_HPP
#define FVM_AVM2_LOADER_JOB_HPP
#include "loader_state.hpp"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{
class Script; /* Calling movie. */


/* [GC:] EN: Queue a load for receiver from the rooted script. Capture input and
 * the optional target before replacing the previous operation.
 * RU: Поставить загрузку receiver в очередь из удерживаемого скрипта.
 * Сохранить input и необязательный target до замены прежнего запроса. */
FVM_Result enqueue_load(Script &script, FVM_Object *receiver, const FVM_Value &input,
                       FVM_Object *target = 0, LoadKind kind = DisplayLoad);


/* EN: Select the slot retaining the latest request for this kind of receiver.
 * RU: Выбрать слот последнего запроса для получателя этого вида. */
unsigned long load_job_slot(LoadKind kind);


/* EN: Read the validated operation kind from a rooted job.
 * RU: Прочитать проверенный вид операции удерживаемого job. */
inline LoadKind load_job_kind(const FVM_Object &job)
{
    return static_cast<LoadKind>(static_cast<unsigned int>(load_slot(&job, JobKind).number));
}


/* EN: Report whether the Loader and its live movie still own job.
 * RU: Проверить, принадлежит ли job текущему Loader и действующему фильму. */
bool current_load_job(FVM_Object *job);


/* [GC:] EN: Cancel a rooted job. Its active step keeps its lease until return.
 * RU: Отменить удерживаемый job. Активный шаг удерживает его до возврата. */
void release_load_job(FVM_Object *job);


/* [GC:] EN: Advance a rooted current job once on its owner. Keep its stream
 * open between turns and release it after completion, cancellation or failure.
 * RU: Продвинуть действующий удерживаемый job у владельца. Сохранить поток
 * между тиками и освободить после завершения, отмены либо ошибки. */
FVM_Result advance_load_job(FVM_Object *job, FVM_ExecutionWorkScope &work);
}
#endif
