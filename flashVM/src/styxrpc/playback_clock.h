/* Copyright (c) 2026 bhgv
 * EN: Owner-only playback timing for the native Styx player.
 * RU: Время исполнения плеера Styx в потоке владельца.
 */
#ifndef FVM_STYXRPC_PLAYBACK_CLOCK_H
#define FVM_STYXRPC_PLAYBACK_CLOCK_H
#include "flashvm/styxrpc_playback.h"
#ifdef __cplusplus
extern "C" {
#endif


/* EN: Return 1 and copy the running period in milliseconds and deadline revision.
 * Return 0 without writing outputs while idle or paused. Call between dispatches.
 * RU: Вернуть 1 и записать период в мс и ревизию срока при исполнении.
 * В паузе и без фильма вернуть 0 без записи. Вызывать между запросами. */
int fvm_styxrpc_playback_clock(FVM_StyxRpcPlayback *playback, double *period, unsigned long *schedule);


/* EN: Borrow the live scene between owner requests. A movie replacement invalidates both pointers.
 * RU: Заимствовать живую сцену между запросами владельца. Замена фильма отзывает оба указателя. */
int fvm_styxrpc_playback_scene(FVM_StyxRpcPlayback *playback, FVM_Context **context, FVM_Object **root);


typedef FVM_Result (*FVM_PlaybackDispatch)(FVM_Context *, FVM_Object *, void *);

/* EN: Invoke one owner callback while playback is running, with debugger stops enabled.
 * RU: Вызвать обработчик в работающем контексте, разрешая остановки отладчика. */
FVM_Result fvm_styxrpc_playback_dispatch(FVM_StyxRpcPlayback *, FVM_PlaybackDispatch, void *);

/* EN: Publish and wake from a worker joined before playback/lane destruction.
 * RU: Опубликовать сигнал из потока, завершённого до уничтожения playback/канала. */
void fvm_styxrpc_playback_wake_worker(void *playback);

/* EN: Read the detached worker publication sequence without borrowing its VM.
 * RU: Прочитать номер сигнала потока без доступа к его VM. */
unsigned long fvm_styxrpc_playback_worker_revision(const FVM_StyxRpcPlayback *);

#ifdef __cplusplus
}
#endif
#endif
