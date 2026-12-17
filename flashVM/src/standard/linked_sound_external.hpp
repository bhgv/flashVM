/* Copyright (c) 2026 bhgv
 * EN: Connect loaded Sound data to the existing owner-thread mixer.
 * RU: Подключение загруженного Sound к микшеру в потоке владельца.
 */
#ifndef FVM_LINKED_SOUND_EXTERNAL_HPP
#define FVM_LINKED_SOUND_EXTERNAL_HPP /* Guard private Sound loading helpers. */
#include "linked_sound_state.hpp"

namespace fvm_linked_sound
{


/* [GC:] EN: Queue a GET for argv[0]. A true argv[1] requests automatic
 * playback as complete frames arrive. The method result is undefined.
 * RU: Поставить GET argv[0] в очередь. Истинный argv[1] включает
 * автозапуск по мере поступления готовых кадров. Результат метода — undefined. */
FVM_Result load_external(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);


/* [GC:] EN: Read received or final bytes from self into out on the owner.
 * RU: Прочитать принятое или полное число байтов self в out у владельца. */
FVM_Result loaded_bytes(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);
FVM_Result total_bytes(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);


/* EN: Report whether the Sound currently owns a pending data request.
 * RU: Проверить, ожидает ли Sound ответ на текущий запрос данных. */
bool external_loading(FVM_Context *context, FVM_Object *self);

/* [GC:] EN: Cancel a pending external load, stop a progressive voice and release
 * the Sound-owned PCM. The native mixer owns independently submitted samples.
 * RU: Отменить ожидающую загрузку, остановить потоковый голос и освободить PCM.
 * Микшер владеет собственными копиями принятых сэмплов. */
void detach_external(FVM_Context *context, FVM_Object *self);


/* [GC:] EN: Determine whether to stop just self's external voices. If a
 * GET is pending, keep loading and cancel its automatic start on completion.
 * RU: Определить, останавливать ли только внешние голоса self. При ожидающем
 * GET сохранить загрузку и отключить автозапуск после её завершения. */
bool stop_external(FVM_Context *context, FVM_Object *self);


/* EN: Set the borrowed external PCM view in request if self has a source.
 * RU: Передать в request заимствованный буфер PCM, если он имеется у self. */
bool external_pcm(FVM_Object *self, FVM_ScriptSoundRequest &request);


/* EN: Report whether the Sound has an open progressive voice.
 * RU: Проверить, открыт ли у Sound потоковый голос. */
bool external_playing(FVM_Object *self);
}
#endif
