/* Copyright (c) 2026 bhgv
 * EN: Pair fixed-size camera frames with the current movie generation on its owner.
 * RU: Доставлять камеры фиксированного размера текущему поколению у владельца.
 */
#include "player_camera.h"
#include "player_media_args.h"
#include "playback_internal.h"
#include "playback_clock.h"
#include <stdio.h>
#include <string.h>

#define CAMERA_OWNER_POLL_MS 10 /* Maximum idle wait while camera worker is active. */


/* EN/RU: Contract in player_camera.h. / Контракт в player_camera.h. */
int fvm_paired_camera_parse(FVM_PairedCameraSource *source, char *const *args)
{
    FVM_PairedCameraSource parsed;
    parsed.data = args[0];
    parsed.control = args[1];
    parsed.width = fvm_media_decimal(args[2], STYXRPC_CAMERA_MAX_EXTENT);
    parsed.height = fvm_media_decimal(args[3], STYXRPC_CAMERA_MAX_EXTENT);
    if (!fvm_media_path(parsed.data) || !fvm_media_path(parsed.control) ||
        !strcmp(parsed.data, parsed.control) || !parsed.width || !parsed.height)
    {
        return 0;
    }
    *source = parsed;
    return 1;
}


/* EN/RU: Contract in player_camera.h. / Контракт в player_camera.h. */
FVM_Result fvm_paired_camera_setup(FVM_PairedCamera *camera, FVM_Context *context)
{
    return camera->source.data ? fvm_avm1_set_camera_source(context, "DisVM camera") : FVM_OK;
}


/* EN: Notify current source of mute or revoke. Dispatch may replace the movie.
 * RU: Уведомить текущий источник о mute или отзыве. Callback может заменить фильм. */
static FVM_Result notify_camera(FVM_Context *context, FVM_Object *root, void *state)
{
    FVM_PairedCamera *camera = state;
    (void)root;
    camera->mute_pending = 0;
    return camera->unavailable ? fvm_avm1_set_camera_source(context, NULL) :
        fvm_avm1_camera_frame(context, NULL);
}


/* EN: Copy one immutable borrowed frame while dispatching on the movie owner.
 * RU: Скопировать один неизменный заимствованный кадр при вызове владельца. */
static FVM_Result deliver(FVM_Context *context, FVM_Object *root, void *state)
{
    (void)root;
    return fvm_avm1_camera_frame(context, state);
}


/* EN: Keep a terminal failure sticky until a new movie, no local fallback.
 * RU: Фиксировать терминальную ошибку до нового фильма, без локального fallback. */
static void fail_capture(FVM_PairedCamera *camera)
{
    camera->unavailable = 1;
    camera->mute_pending = 1;
    fputs("flashvm_styx_player: DisVM camera unavailable\n", stderr);
}


/* EN/RU: Contract in player_camera.h. / Контракт в player_camera.h. */
FVM_Result fvm_paired_camera_poll(FVM_PairedCamera *camera, FVM_StyxRpcPlayback *playback,
    int *wait_ms)
{
    int running;
    if (!camera->source.data)
    {
        return FVM_OK;
    }
    if (camera->epoch != playback->scene_epoch)
    {
        camera->epoch = playback->scene_epoch;
        camera->unavailable = 0;
        camera->mute_pending = 0;
    }
    running = playback->state == PLAYBACK_RUNNING;
    if (camera->worker && !camera->retiring && (!running || camera->worker_epoch != camera->epoch))
    {
        camera->retiring = 1;
        fvm_paired_camera_stop(camera->worker);
        if (camera->epoch == camera->worker_epoch)
        {
            camera->mute_pending = 1;
        }
    }
    if (camera->worker && fvm_paired_camera_finished(camera->worker))
    {
        if (!camera->retiring && camera->epoch == camera->worker_epoch)
        {
            fail_capture(camera);
        }
        fvm_paired_camera_destroy(camera->worker);
        camera->worker = NULL;
        camera->retiring = 0;
    }
    if (running && camera->mute_pending)
    {
        *wait_ms = 0;
        return fvm_styxrpc_playback_dispatch(playback, notify_camera, camera);
    }
    if (running && !camera->unavailable)
    {
        /* EN: The grant is fixed geometry. A script preference cannot select
         * a different provider or reconfigure the delegated native device.
         * RU: Разрешены фиксированные размеры; предпочтение сценария не
         * выбирает другой источник и не перенастраивает выданное устройство. */
        FVM_AVM1CameraMode requested;
        FVM_Result mode;
        requested.struct_size = sizeof(requested);
        mode = fvm_avm1_camera_take_mode(playback->context, &requested);
        if (mode != FVM_OK && mode != FVM_NOT_FOUND)
        {
            return mode;
        }
    }
    if (running && !camera->unavailable && !camera->worker)
    {
        camera->worker = fvm_paired_camera_start(camera->session, &camera->source);
        if (!camera->worker)
        {
            fail_capture(camera);
            *wait_ms = 0;
            return fvm_styxrpc_playback_dispatch(playback, notify_camera, camera);
        }
        camera->worker_epoch = camera->epoch;
    }
    if (camera->worker)
    {
        if (*wait_ms < 0 || *wait_ms > CAMERA_OWNER_POLL_MS)
        {
            *wait_ms = CAMERA_OWNER_POLL_MS;
        }
        if (running && !camera->retiring)
        {
            FVM_MediaFrame frame;
            if (fvm_paired_camera_take(camera->worker, &frame))
            {
                return fvm_styxrpc_playback_dispatch(playback, deliver, &frame);
            }
        }
    }
    return FVM_OK;
}
