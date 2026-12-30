/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deliver queued FRE notifications on the VM owner thread.
 * RU: Доставлять уведомления FRE из очереди в потоке владельца VM.
 */
#ifndef FVM_AVM2_FRE_STATUS_HPP
#define FVM_AVM2_FRE_STATUS_HPP /* Private declarations / Внутренние объявления. */
#include "flashvm/flashvm.h"


/* [GC:] EN: Test a live target for EventDispatcher compatibility before taking
 * a message from the owner queue. This does not retain the target.
 * RU: Проверить живую цель target на совместимость с EventDispatcher до
 * извлечения сообщения из очереди owner. Проверка не удерживает цель. */
bool fvm_fre_status_target(FVM_Context *owner, FVM_Object *target);


/* [GC:] EN: Copy NUL-terminated UTF-8 code and level into owner and dispatch
 * StatusEvent.STATUS to target. A valid target without listeners succeeds.
 * RU: Скопировать строки UTF-8 code и level с завершающим нулём в owner
 * и доставить StatusEvent.STATUS цели target. Без слушателей вернуть успех. */
FVM_Result fvm_fre_deliver_status(FVM_Context *owner, FVM_Object *target, const char *code, const char *level);
#endif
