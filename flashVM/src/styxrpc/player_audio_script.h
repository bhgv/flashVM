/* Copyright (c) 2026 bhgv
 * EN: Linked Sound requests and software FIFO completion tickets.
 * RU: Запросы связанного Sound и билеты завершения программной FIFO.
 */
#ifndef FVM_PLAYER_AUDIO_SCRIPT_H
#define FVM_PLAYER_AUDIO_SCRIPT_H
#include "player_audio.h"
#include "../swf/script_sound.h"

/* EN: Drop all pending completions and reset software frame accounting.
 * RU: Отменить все ожидающие завершения и сбросить часы программной очереди. */
void fvm_paired_audio_reset_clock(FVM_PairedAudio *);

/* EN: Cancel matching numeric identities; zero selects all, nonzero ID
 * also selects its source dictionary. No callback.
 * RU: Отменить совпавшие числовые идентификаторы; ноль выбирает все,
 * ненулевой ID также выбирает словарь источника. Без callback. */
void fvm_paired_audio_cancel_tickets(FVM_PairedAudio *, unsigned long instance,
    unsigned long scope, unsigned long source, unsigned id);

/* EN: Before reading frames, record each ticket's bounded available PCM endpoint.
 * Only advances a stream ticket if the next mix contains its samples.
 * RU: Перед чтением frames обновить границу доступного PCM каждого билета.
 * Потоковый билет продвигается только при наличии его отсчётов в блоке. */
FVM_Result fvm_paired_audio_track_streams(FVM_PairedAudio *audio, size_t frames);


/* [GC:] EN: Copy entered-frame root/child PCM, retain a clip pin only on success.
 * No worker lock or wire I/O. context is the current generation, clip its timeline.
 * RU: Скопировать PCM кадра корневого/дочернего clip в текущем context, закрепить клип
 * только при успехе. Без блокировки worker и сетевого I/O. */
FVM_Result fvm_paired_audio_child(FVM_Context *, FVM_Object *,
    FVM_ScriptSoundRequest *, FVM_PairedAudio *);

/* [GC:] EN: Reconcile pins/voices to the current attached scene and clip state.
 * Call on the VM owner after frame dispatch and before mixing. Removed clips
 * lose future mixer PCM; prepared/queued mixed samples cannot be recalled.
 * RU: Сверить закрепления и голоса со сценой и состоянием клипов. Вызов у владельца
 * после кадра до смешивания. Удалённые клипы теряют будущий PCM микшера;
 * уже смешанные и переданные отсчёты выборочно не отозвать. */
FVM_Result fvm_paired_audio_child_sync(FVM_Context *, FVM_Object *, FVM_PairedAudio *);

/* EN: Owner-only request handler; never reads a file or accesses a device.
 * RU: Обработчик только владельца; не читает файл и не обращается к устройству. */
FVM_Result fvm_paired_audio_script(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest *, void *);
#endif
