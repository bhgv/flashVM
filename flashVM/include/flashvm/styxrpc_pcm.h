/* Copyright (c) 2026 bhgv
 * EN: Explicit host PCM binding to DisVM-authorized StyxRPC device files.
 * RU: Явная привязка PCM хоста к выданным DisVM файлам устройств StyxRPC.
 */
#ifndef FLASHVM_STYXRPC_PCM_H
#define FLASHVM_STYXRPC_PCM_H

#include "multimedia.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FVM_STYX_PCM_CAPTURE 1U        /* Capture from an authorized file. */
#define FVM_STYX_PCM_PLAYBACK 2U       /* Playback to an authorized file. */
#define FVM_STYX_PCM_MAX_FRAMES 4096U  /* Maximum frames per explicit host transfer. */

struct StyxClient; /* Borrowed attached session, selected by host. */
typedef struct FVM_StyxPcm FVM_StyxPcm; /* Owned one-direction exact open fid. */
typedef int (*FVM_StyxPcmStop)(void *state); /* Borrowed caller-side cancellation predicate. */


/* EN: Read explicitly selected ctl, check the exact canonical PCM format, open
 * the selected data file for one direction. Borrow session only during open;
 * the owned fid retains the client. Copy format, borrow stop/state until close.
 * Stop is checked before admission and after data open; metadata/data reads
 * and writes are cancellable. Open/clunk attempts use the ordinary RPC
 * deadline, so even canceled admission can wait on the host I/O worker.
 * No implicit paths or native fallback.
 * RU: Прочитать явно выбранный ctl, проверить точный канонический PCM-формат,
 * открыть выбранный data для одного направления. Session заимствован на open;
 * fid удерживает клиента. Копировать формат, заимствовать stop/state до close.
 * Stop проверяется до допуска и после open данных; чтение метаданных и
 * данных, запись данных отменяемы. Open/clunk по обычному таймауту RPC;
 * даже отменённый допуск может ждать в рабочем потоке. Без путей/fallback. */
FVM_Result fvm_styxrpc_pcm_open(struct StyxClient *session, const char *data,
    const char *control, unsigned direction, unsigned rate, unsigned channels,
    FVM_StyxPcmStop stop, void *state, FVM_StyxPcm **out);


/* EN: Capture exactly frames into native-endian caller-owned short storage
 * of at least capacity_values channel values. On success out_frame borrows
 * destination. On error clear out_frame; disregard destination. Retire on
 * I/O failure/cancel. Serialize here, send and close on the same host worker.
 * RU: Захватить ровно frames в short-буфер вызывающего native-endian,
 * минимум capacity_values значений каналов. При успехе out_frame заимствует
 * destination. При ошибке обнулить out_frame; буфер не использовать.
 * При ошибке I/O или отмене прекратить поток. Сериализовать с send/close. */
FVM_Result fvm_styxrpc_pcm_recv(FVM_StyxPcm *stream, size_t frames, short *destination,
    size_t capacity_values, FVM_MediaFrame *out_frame);


/* EN: Validate and submit a native S16 interleaved audio frame with exact
 * geometry. Acknowledgment is not drain. Retire on short/error/cancel;
 * no replay of uncertain writes. Serialized, may wait on the host I/O worker.
 * RU: Проверить и отправить чередующийся native S16 аудиокадр точной
 * геометрии. Подтверждение не drain. Короткая передача/ошибка/отмена
 * прекращают поток; без повторов. Сериализовать, может ждать на I/O worker. */
FVM_Result fvm_styxrpc_pcm_send(FVM_StyxPcm *stream, const FVM_MediaFrame *frame);


/* EN: Fill the existing synchronous media-output table (borrow stream).
 * Stop closes the fid and is idempotent. No writes after stop; unregister
 * the table before close. Only use from a host thread permitted to wait.
 * RU: Заполнить существующую синхронную таблицу media-output (stream
 * заимствован). Stop закрывает fid идемпотентно; запись после stop запрещена.
 * Снять таблицу до close. Вызывать лишь из потока, где разрешено ожидание. */
FVM_Result fvm_styxrpc_pcm_output(FVM_StyxPcm *stream, FVM_MediaOutput *out);


/* EN: Consume the owned stream/fid (NULL accepted) on a serialized host I/O
 * thread. Complete the bounded clunk attempt before returning, not by a
 * detached cleanup thread. Close may wait; retire borrowed output callbacks.
 * RU: Освободить собственный поток/fid (NULL допустим) в сериализованном
 * I/O-потоке хоста. Закончить ограниченную попытку clunk до возврата,
 * не в отдельном потоке. Close может ждать; заимствованные callback сняты. */
void fvm_styxrpc_pcm_close(FVM_StyxPcm *stream);

#ifdef __cplusplus
}
#endif
#endif
