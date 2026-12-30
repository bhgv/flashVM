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

/* EN: Owner-only request handler; never reads a file or accesses a device.
 * RU: Обработчик только владельца; не читает файл и не обращается к устройству. */
FVM_Result fvm_paired_audio_script(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest *, void *);
#endif
