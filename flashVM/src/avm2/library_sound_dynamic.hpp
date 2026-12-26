/* Copyright (c) 2026 bhgv
 * [GC:] EN: Admit and queue generated Sound data on the VM owner.
 * RU: Разрешать и ставить генерацию Sound в очередь потока VM.
 */
#ifndef FVM_AVM2_LIBRARY_SOUND_DYNAMIC_HPP
#define FVM_AVM2_LIBRARY_SOUND_DYNAMIC_HPP
#include "names.hpp"

namespace fvm_avm2
{


/* [GC:] EN: Test whether empty sound has a SampleData listener in SWF 10
 * and a progressive host. No script is called.
 * RU: Проверить наличие слушателя SampleData у пустого Sound в SWF 10
 * и потокового хоста. Скрипт не вызывается. */
FVM_Result dynamic_sound_available(FVM_Context *context, FVM_Object &sound, bool &available);


/* [GC:] EN: Queue a channel's first block for the next owner poll. Return
 * null in out if the Sound has changed during argument coercion.
 * RU: Поставить первый блок канала в очередь следующего опроса владельца.
 * Вернуть null в out, если Sound изменился во время приведения аргументов. */
FVM_Result queue_dynamic_sound(FVM_Context *context, FVM_Object &sound, FVM_Object &channel, FVM_Value &out);


/* [GC:] EN: Cancel further data callbacks for a stopped channel.
 * RU: Отменить следующие запросы данных остановленного канала. */
void cancel_dynamic_sound(FVM_Object &channel);
}
#endif
