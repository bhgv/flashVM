/* Copyright (c) 2026 bhgv
 * EN: A bounded cancellable microphone reader owned by the paired player.
 * RU: Ограниченный отменяемый читатель микрофона парного плеера.
 */
#ifndef FVM_STYXRPC_PLAYER_PCM_CAPTURE_H
#define FVM_STYXRPC_PLAYER_PCM_CAPTURE_H

#include "flashvm/avm1_microphone.h"

#define FVM_PAIRED_MIC_INPUT_MIN 44100U /* Permit downsampling to every Flash microphone rate. */
#define FVM_PAIRED_MIC_INPUT_MAX 192000U /* Highest supported provider sample rate in Hz. */
#define FVM_PAIRED_MIC_BLOCKS_PER_SECOND 100U /* Roughly ten milliseconds per provider read. */
#define FVM_PAIRED_MIC_QUEUE_BLOCKS 32U /* Bound the owner backlog to about 320 ms. */
#define FVM_PAIRED_MIC_BLOCK_SAMPLES (FVM_AVM1_MICROPHONE_HIGH_HZ / FVM_PAIRED_MIC_BLOCKS_PER_SECOND + 2U) /* Mono capacity with fractional carry. */

struct StyxClient; /* Borrowed attached DisVM session through join. */
typedef struct FVM_PairedMicWorker FVM_PairedMicWorker; /* Owned native reader, no VM pointers. */


/* EN: One explicit host-selected VFS microphone grant; never local device names.
 * RU: Одно явно выбранное хостом право VFS на микрофон; не имя устройства ОС. */
typedef struct FVM_PairedMicSource
{
    const char *data;    /* Borrowed relative data path through worker join. */
    const char *control; /* Borrowed relative canonical control path through join. */
    unsigned rate;       /* Exact provider rate in Hz: 44100..192000. */
    unsigned channels;   /* Exact provider channels: one or two. */
} FVM_PairedMicSource;


/* EN: One owner-copyable mono PCM block (native S16).
 * RU: Один копируемый владельцем mono PCM-блок (native S16). */
typedef struct FVM_PairedMicBlock
{
    short samples[FVM_PAIRED_MIC_BLOCK_SAMPLES]; /* Owned values, no transport storage borrowed. */
    size_t count;                               /* Actual output sample count. */
} FVM_PairedMicBlock;


/* EN: Validate source and requested output rate, allocate queue and start
 * native reader. I/O occurs on its thread only. Borrow paths and session
 * until destroy. Output rate is a supported Flash microphone rate.
 * RU: Проверить источник и выходную частоту, создать очередь и читателя.
 * I/O только в его потоке. Пути/session заимствованы до destroy.
 * Выходная частота из допустимых Flash Microphone. */
FVM_PairedMicWorker *fvm_paired_mic_start(struct StyxClient *session,
    const FVM_PairedMicSource *source, unsigned output_rate);


/* EN: Request cancellation without waiting. Pending samples are no longer
 * delivered. Idempotent on a live worker (NULL accepted).
 * RU: Запросить отмену без ожидания. Накопленные семплы больше не выдаются.
 * Идемпотентно на живом читателе (NULL допустим). */
void fvm_paired_mic_stop(FVM_PairedMicWorker *worker);


/* EN: Return 1 with a copied block, 0 when empty, -1 if a failed or stopped
 * stream cannot deliver data. Does not perform transport I/O.
 * RU: Вернуть 1 с копией блока, 0 при пустой очереди, -1 если остановленный
 * или ошибочный поток не выдаёт данные. Нет транспортного I/O. */
int fvm_paired_mic_recv(FVM_PairedMicWorker *worker, FVM_PairedMicBlock *block);


/* EN: Return 1 only when the thread has finished (or worker is NULL).
 * A finished noncancelled reader is a terminal error, never implicit EOF.
 * RU: Вернуть 1 только после завершения потока (или worker NULL).
 * Завершившийся без отмены читатель — терминальная ошибка, не EOF. */
int fvm_paired_mic_finished(const FVM_PairedMicWorker *worker);


/* EN: Stop, join and consume worker (NULL accepted). May wait for a retired
 * transport operation. Call on shutdown after disconnect, or after finished.
 * RU: Остановить, дождаться и освободить worker (NULL допустим).
 * Может ждать завершения транспортной операции. При выключении использовать
 * после разрыва связи либо после finished. */
void fvm_paired_mic_destroy(FVM_PairedMicWorker *worker);

#endif
