/* Copyright (c) 2026 bhgv
 * EN: Named and indexed access to context and clip AVM1 settings.
 * RU: Именованный и индексный доступ к настройкам контекста и клипа AVM1.
 */
#ifndef FVM_MOVIECLIP_LEGACY_OPTIONS_HPP
#define FVM_MOVIECLIP_LEGACY_OPTIONS_HPP /* Guard the private option interfaces. */
#include "flashvm/value.h"


/* EN: Read the native option of clip at index into out without running AVM1.
 * RU: Прочитать нативную настройку клипа по индексу в out без запуска AVM1. */
FVM_Result fvm_movieclip_legacy_option_read(FVM_Context *, FVM_Object *, unsigned int, FVM_Value *);


/* [GC:] EN: Convert rooted input for clip and index. Indexed root focus may collect through valueOf.
 * RU: Преобразовать удерживаемое значение для клипа и индекса. Индексная настройка корня вызывает valueOf. */
FVM_Result fvm_movieclip_legacy_option_write(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value &, bool indexed);


/* [GC:] EN: Convert a rooted setting input in context. SWF4 setting strings require a complete number.
 * RU: Преобразовать удерживаемую настройку контекста. Строка SWF4 должна содержать полное число. */
FVM_Result fvm_movieclip_option_number(FVM_Context *, const FVM_Value &, double &);


/* EN: Fill the unpublished prototype with the two accessor descriptors; allocation may fail.
 * RU: Заполнить ещё не опубликованный прототип дескрипторами. Возможно исключение при нехватке памяти. */
void fvm_movieclip_bind_legacy_options(FVM_Object *prototype);


/* EN: Return the stable graph ID of callback, or zero when it is unrelated.
 * RU: Вернуть постоянный ID обработчика либо ноль для другого обработчика. */
unsigned long fvm_movieclip_legacy_option_callback_id(FVM_NativeFunction callback);


/* EN: Restore the callback for a supported graph ID, or return null.
 * RU: Восстановить обработчик по поддерживаемому ID графа либо вернуть null. */
FVM_NativeFunction fvm_movieclip_legacy_option_callback_from_id(unsigned long id);
#endif
