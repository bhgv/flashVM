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
 * playback after decoding. The method result is undefined.
 * RU: Поставить GET argv[0] в очередь. Истинный argv[1] включает
 * автозапуск после декодирования. Результат метода — undefined. */
FVM_Result load_external(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);


/* [GC:] EN: Read received or final bytes from self into out on the owner.
 * RU: Прочитать принятое или полное число байтов self в out у владельца. */
FVM_Result loaded_bytes(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);
FVM_Result total_bytes(FVM_Context *, FVM_Object *, unsigned int, const FVM_Value *, FVM_Value *, void *);


/* [GC:] EN: Cancel a pending external load and release decoded PCM owned by
 * self. Already submitted voices retain their own storage.
 * RU: Отменить ожидающую загрузку и освободить PCM, принадлежащий self.
 * Микшер сохраняет собственные копии уже принятых голосов. */
void detach_external(FVM_Context *context, FVM_Object *self);


/* [GC:] EN: Determine whether to stop just self's external voices. If a
 * GET is pending, keep loading and cancel its automatic start on completion.
 * RU: Определить, останавливать ли только внешние голоса self. При ожидающем
 * GET сохранить загрузку и отключить автозапуск после её завершения. */
bool stop_external(FVM_Context *context, FVM_Object *self);


/* EN: Set the borrowed external PCM view in request if self has a source.
 * RU: Передать в request заимствованный буфер PCM, если он имеется у self. */
bool external_pcm(FVM_Object *self, FVM_ScriptSoundRequest &request);
}
#endif
