/* Copyright (c) 2026 bhgv
 * [GC:] EN: Advance one deferred Loader operation and retire its owned source.
 * RU: Продвинуть один отложенный запрос Loader и освободить его источник.
 */
#ifndef FVM_AVM2_LOADER_JOB_HPP
#define FVM_AVM2_LOADER_JOB_HPP
#include "flashvm/flashvm.h"

class FVM_ExecutionWorkScope;

namespace fvm_avm2
{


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
