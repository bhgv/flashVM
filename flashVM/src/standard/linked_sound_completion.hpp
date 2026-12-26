/* Copyright (c) 2026 bhgv
 * [GC:] EN: Retain owner-side Sound receivers through native playback completion.
 * RU: Удерживать Sound в потоке владельца до завершения воспроизведения.
 */
#ifndef FVM_LINKED_SOUND_COMPLETION_HPP
#define FVM_LINKED_SOUND_COMPLETION_HPP /* Internal lifecycle contract. */
#include "../swf/script_sound.h"

/* [GC:] Send a non-reentrant numeric request without publishing VM pointers to a worker. */
FVM_Result fvm_linked_sound_deliver(FVM_Context *, FVM_Object *, FVM_ScriptSoundRequest &);
/* [GC:] Adopt a playback ticket after successful native submission. */
FVM_Result fvm_linked_sound_start(FVM_Context *, FVM_Object *, FVM_Object *, FVM_ScriptSoundRequest &);
/* EN: Producer progress returned only on the VM owner.
 * RU: Состояние производителя возвращается только потоку VM. */
enum FVM_LinkedSoundProduction
{
    FVM_SOUND_PRODUCER_KEEP,      /* EN/RU: Refill later / Пополнить позднее. */
    FVM_SOUND_PRODUCER_DRAIN,     /* EN/RU: Wait for native completion / Дождаться конца. */
    FVM_SOUND_PRODUCER_CANCEL,    /* EN/RU: Stop without completion / Отмена без события. */
    FVM_SOUND_PRODUCER_EMPTY      /* EN/RU: No initial PCM; natural finish / Пустой старт. */
};

/* [GC:] EN: Produce one block for channel, first before START, later after POLL.
 * No audio worker invokes this callback. It may execute guest code.
 * RU: Произвести блок channel: first до START, затем после POLL.
 * Аудиопоток не вызывает эту функцию; допустимо исполнение скрипта. */
typedef FVM_Result (*FVM_LinkedSoundProducer)(FVM_Context *, FVM_Object *, bool, FVM_LinkedSoundProduction &);


/* [GC:] EN: Queue initial dynamic dispatch, pinning voice and channel until
 * completion or cancellation. The first call occurs at the next owner poll.
 * RU: Поставить первую динамическую доставку в очередь, удерживая voice и
 * channel до завершения или отмены. Первый вызов — при следующем опросе владельца. */
FVM_Result fvm_linked_sound_queue_producer(FVM_Context *, FVM_Object *voice,
    unsigned long instance, FVM_Object *channel, FVM_LinkedSoundProducer);

/* EN: Stop all queued dynamic producers, including first blocks not yet
 * submitted. Do not remove entries during a reentrant owner callback.
 * RU: Отменить все динамические производители, включая ещё не переданные
 * первые блоки. Не удалять записи во время повторного входа callback. */
void fvm_linked_sound_cancel_producers(FVM_Context *);


/* EN: Check whether instance still has its admitted producer after user code.
 * RU: Проверить, остался ли допущенный производитель instance после скрипта. */
bool fvm_linked_sound_producer_active(FVM_Context *, unsigned long instance);

/* [GC:] Discard unpublished completions and release pins on source/provider replacement. */
void fvm_linked_sound_clear(FVM_Context *);
#endif
