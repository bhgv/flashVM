/* Copyright (c) 2026 bhgv
 * [GC:] EN: Deliver queued FRE notifications on the VM owner thread.
 * RU: Доставлять уведомления FRE из очереди в потоке владельца VM.
 */
#ifndef FVM_AVM2_FRE_STATUS_HPP
#define FVM_AVM2_FRE_STATUS_HPP /* Private declarations / Внутренние объявления. */
#include "flashvm/flashvm.h"
#include "flashvm/value.h"

const unsigned long FvmFreAirSlot = 2; /* AS3 lifetime marker / Владение AS3. */


/* [GC:] EN: Make one AS3-owned target from two checked AIR arguments on owner.
 * Unknown IDs and unavailable factories return null in out.
 * RU: Создать цель AS3 на owner по двум аргументам AIR. Неизвестные
 * идентификаторы и недоступные фабрики возвращают null в out. */
FVM_Result fvm_fre_air_create(FVM_Context *owner, const FVM_Value *args, FVM_Value &out);


/* EN: Load the exact delayed AIR ID with a null folder on owner.
 * RU: Активировать у owner точный отложенный ID AIR с каталогом null. */
FVM_Result fvm_fre_air_load(FVM_Context *owner, const FVM_Value *args, FVM_Value &out);


/* [GC:] EN: Find or create the managed metadata of a published identity.
 * RU: Найти или создать объект метаданных опубликованного идентификатора. */
FVM_Result fvm_fre_air_info(FVM_Context *owner, const FVM_Value &identity, FVM_Value &out);


/* [GC:] EN: Test the exact managed identity, optionally starting it once.
 * Stale metadata never points at a replacement with the same spelling.
 * RU: Проверить точную привязку объекта, при запросе запустить однократно.
 * Старый объект не обращается к новой регистрации с тем же именем. */
FVM_Result fvm_fre_air_info_state(FVM_Context *owner, FVM_Object *info, bool load, FVM_Value &out);


/* [GC:] EN: Dispose only the exact AS3-owned receiver. Host proxies stay private.
 * RU: Завершить только исходный объект AS3. Объекты хоста остаются частными. */
FVM_Result fvm_fre_air_dispose(FVM_Context *owner, FVM_Object *proxy);



const unsigned long FvmFreCallSlot = 1; /* Slot zero is EventDelegate / В нулевом слоте EventDelegate. */


/* EN: Validate the first of count borrowed call arguments as an export key.
 * RU: Проверить первый из count аргументов как имя экспортированной функции. */
bool fvm_fre_call_key(size_t count, const FVM_Value *args);


/* [GC:] EN: Borrow the protected dispatcher only on a host-created event
 * target with a private native lease in the designated slot.
 * RU: Заимствовать диспетчер только у созданного хостом получателя событий
 * с закрытой нативной регистрацией в назначенном слоте. */
const FVM_Value *fvm_fre_call_member(FVM_Context *owner, const FVM_Value &receiver, const FVM_Value &name);


/* [GC:] EN: Get or set the ActionScript data slot on the original FRE proxy.
 * Pass exactly one of input and output. A retired slot cannot be shadowed.
 * RU: Прочитать или заменить данные ActionScript исходного объекта FRE.
 * Передать только input или output. После отзыва свойство нельзя подменить. */
FVM_Result fvm_fre_proxy_script(FVM_Context *owner, FVM_Object *proxy,
    const FVM_Value *input, FVM_Value *output);


/* [GC:] EN: Deliver at most one guest notification on an idle player tick.
 * A listener may dispose any instance, including its own target.
 * RU: Доставить не более одного уведомления AS3 при продвижении плеера.
 * Слушатель вправе завершить любой экземпляр, включая свою цель. */
FVM_Result fvm_fre_air_pump(FVM_Context *owner);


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
