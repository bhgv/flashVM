/* Copyright (c) 2026 bhgv
 * EN: Expose the private mixer operations for a progressively filled Sound voice.
 * RU: Закрытые операции микшера для постепенно пополняемого голоса Sound.
 */
#ifndef FVM_SOUND_VOICE_PCM_HPP
#define FVM_SOUND_VOICE_PCM_HPP /* Private C++ PCM voice helpers. */

#include "script_sound.h"


/* EN: Check whether voice still accepts PCM. The caller holds the mixer lock.
 * RU: Проверить, принимает ли voice PCM. Вызывающий держит блокировку микшера. */
bool fvm_script_sound_voice_stream_open(const FVM_SWFSoundVoice *voice);


/* EN: Inspect ownership without retaining a VM edge. / RU: Проверить владельца без ссылки на VM. */
bool fvm_script_sound_voice_is_timeline(const FVM_SWFSoundVoice *voice);


/* EN: Copy into an open voice under the mixer lock. Budget bounds additional
 * retained bytes. Preserve the voice on failure and borrow request only during
 * the call. A closed request with no samples seals the current PCM extent.
 * RU: Скопировать данные в открытый голос под блокировкой микшера. Budget
 * ограничивает прирост памяти. При ошибке сохранить голос. Request заимствован
 * на время вызова. Пустой закрывающий запрос завершает приём PCM. */
FVM_Result fvm_script_sound_voice_append(FVM_SWFSoundVoice *voice, const FVM_ScriptSoundRequest &request,
    size_t budget);

#endif
