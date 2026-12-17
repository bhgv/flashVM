/* Copyright (c) 2026 bhgv
 * EN: Install the AVM1 Microphone class and identify host-owned capture sources.
 * RU: Установить класс Microphone AVM1 и определять источники захвата хоста.
 */
#ifndef FVM_AVM1_MICROPHONE_HPP
#define FVM_AVM1_MICROPHONE_HPP /* Private class installation and native receiver identity. */
#include "../core/runtime.hpp"
#include "movieclip_storage.hpp"

#define FVM_MICROPHONE_CLASS_VERSION 0x0080U /* The AS2 Microphone class is visible in SWF 6 and later. */

namespace fvm_microphone
{

/* [GC:] EN: Stage the Microphone class in the standard globals being installed.
 * RU: Добавить класс Microphone в устанавливаемые стандартные глобальные имена. */
FVM_Result stage(FVM_Context *, fvm_movieclip_storage::Properties &);

/* EN: Verify that the borrowed script object is a native microphone of context.
 * RU: Проверить, что заимствованный объект — нативный микрофон этого контекста. */
bool is_source(FVM_Context *context, FVM_Object *object);

/* [GC:] EN: Request or end local monitoring on the granted source. Disable on owner replacement.
 * RU: Включить или выключить местное прослушивание выданного источника. Сбросить при замене владельца. */
FVM_Result set_monitor(FVM_Object &microphone, bool enable);
void reset_monitor(FVM_Context *context);


/* [GC:] EN: Read or replace the five local routing scalars and update an active monitor voice.
 * RU: Прочитать либо заменить пять коэффициентов и обновить активный голос прослушивания. */
FVM_Result monitor_transform(FVM_Object &microphone, double *profile, bool write);


/* EN: Translate stable builtin method IDs for portable graphs.
 * RU: Преобразовать постоянные номера встроенных методов для переносимых графов. */
unsigned long callback_id(FVM_NativeFunction);
FVM_NativeFunction callback_from_id(unsigned long);
}
#endif
