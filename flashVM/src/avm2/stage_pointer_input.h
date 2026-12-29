/* Copyright (c) 2026 bhgv
 * EN: Opt an authored AS3 desktop into Stage-owned mouse delivery.
 * RU: Подключать доставку мыши через Stage для авторского рабочего стола AS3.
 */
#ifndef FVM_STAGE_POINTER_INPUT_H
#define FVM_STAGE_POINTER_INPUT_H
#include "flashvm/value.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* [GC:] EN: Enable direct native text selection on the current rooted Stage.
 * The owner opting in uses AS3 listeners for this Stage's mouse events.
 * RU: Включить прямое нативное выделение текста для удерживаемой Stage.
 * Владелец этого режима использует для событий мыши обработчики AS3. */
FVM_Result fvm_enable_stage_pointer_input(FVM_Context *);

/* EN: Report Stage-owned pointer delivery for the supplied movie root.
 * RU: Проверить, обслуживает ли Stage события указателя данного корня. */
int fvm_stage_pointer_input_enabled(FVM_Context *, FVM_Object *root);

#ifdef __cplusplus
}
#endif
#endif
