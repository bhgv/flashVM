/* Copyright (c) 2026 bhgv
 * EN: Paired owner's explicit camera grant and cancellable frame reader.
 * RU: Явно выданная камера владельца и отменяемый читатель кадров.
 */
#ifndef FVM_PLAYER_CAMERA_H
#define FVM_PLAYER_CAMERA_H
#include "flashvm/avm1_camera.h"
#include "flashvm/styxrpc_playback.h"
#include "styxrpc/camera_control.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FVM_PairedCameraWorker FVM_PairedCameraWorker; /* Opaque I/O worker. */


/* EN: One immutable VFS grant, paths borrowed for the entire player session.
 * RU: Неизменное разрешение VFS, пути заимствованы на время сеанса. */
typedef struct FVM_PairedCameraSource
{
    const char *data; /* Explicit relative frame stream path. */
    const char *control; /* Explicit relative canonical metadata path. */
    unsigned width; /* Fixed width in pixels. */
    unsigned height; /* Fixed height in pixels. */
} FVM_PairedCameraSource;


/* EN: Owner-only controller, initialized to zero per paired session.
 * RU: Контроллер только владельца, начальное состояние нулевое на сеанс. */
typedef struct FVM_PairedCamera
{
    struct StyxClient *session; /* Borrowed attached namespace. */
    FVM_PairedCameraSource source; /* Grant copied, paths borrowed. */
    FVM_PairedCameraWorker *worker; /* Owned reader, possibly retiring. */
    unsigned long epoch; /* Last observed movie generation. */
    unsigned long worker_epoch; /* Generation admitted by reader. */
    int retiring; /* Stop requested; no more deliveries. */
    int unavailable; /* Terminal failure for this movie generation. */
    int mute_pending; /* Owner notification still required. */
} FVM_PairedCamera;


/* EN: Parse four borrowed grant arguments; leave source unchanged on refusal.
 * RU: Разобрать четыре аргумента разрешения; при отказе source не менять. */
int fvm_paired_camera_parse(FVM_PairedCameraSource *source, char *const *args);


/* EN: Register authorized source on new context owner, without device I/O.
 * RU: Зарегистрировать выданный источник у нового владельца, без I/O. */
FVM_Result fvm_paired_camera_setup(FVM_PairedCamera *camera, FVM_Context *context);


/* EN: Start or retire worker and deliver at most one complete frame without network
 * waits. Reduce wait_ms while a worker is alive. Movie callbacks may replace scene.
 * RU: Запустить/остановить worker и передать не более одного кадра без ожидания
 * сети. Сократить wait_ms при живом worker. Callback может заменить сцену. */
FVM_Result fvm_paired_camera_poll(FVM_PairedCamera *camera, FVM_StyxRpcPlayback *playback,
    int *wait_ms);


/* EN: Request worker cancellation without joining; NULL accepted.
 * RU: Запросить отмену worker без join; NULL допустим. */
void fvm_paired_camera_stop(FVM_PairedCameraWorker *worker);


/* EN: Join and destroy a finished worker, or after session shutdown.
 * RU: Присоединить и уничтожить завершённый worker или после shutdown сеанса. */
void fvm_paired_camera_destroy(FVM_PairedCameraWorker *worker);


/* EN: Create one reader with three bounded frame buffers. Borrow session/grant until destroy.
 * RU: Создать читателя с тремя ограниченными буферами. Заимствовать session/grant до destroy. */
FVM_PairedCameraWorker *fvm_paired_camera_start(struct StyxClient *session,
    const FVM_PairedCameraSource *source);


/* EN: Observe worker exit without waiting. NULL counts as finished.
 * RU: Проверить завершение без ожидания. NULL считается завершённым. */
int fvm_paired_camera_finished(FVM_PairedCameraWorker *worker);


/* EN: On owner, exchange the latest complete frame with a spare buffer. On success
 * borrow pixels until next take or destroy; no VM or network operation.
 * RU: У владельца обменять последний целый кадр на запасной буфер. При успехе
 * пиксели заимствованы до следующего take/destroy; без VM и сети. */
int fvm_paired_camera_take(FVM_PairedCameraWorker *worker, FVM_MediaFrame *frame);

#ifdef __cplusplus
}
#endif
#endif
