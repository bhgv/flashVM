/* Copyright (c) 2026 bhgv
 * EN: Shared player playback implementation; included in owner-thread dependency order.
 * RU: Shared player playback; подключается в порядке owner-thread зависимостей.
 */
#include "flashvm/stage.h"


#include "device_font.inc"
#ifdef FVM_DESKTOP_V4L2_CAMERA
#include "../../linux/camera.h"
#define FVM_DESKTOP_CAMERA_WAIT_MS 16 /* Keep camera polling responsive between slow timeline ticks. */
#define FVM_DESKTOP_CAMERA_SWF_MIN 6U /* AS2 Camera is installed beginning with SWF 6. */
#endif
#ifdef FVM_DESKTOP_GTK_FILE_CHOOSER
#include "../../linux/file_chooser.h"
#endif

/* EN: Sample the Stage clock on the owner and apply the requested desktop speed.
 * If deadline is supplied, retain the previous scheduled frame's position.
 * RU: Прочитать часы Stage в потоке владельца и применить заданную скорость.
 * Если передан deadline, сохранить положение предыдущего запланированного кадра. */
static FVM_Result refresh_playback_period(FVM_Context *context, const FVM_DesktopOptions *options,
    double *period, double *deadline)
{
    double stage_rate, scaled, updated;
    FVM_Result result;
    if (options->fps)
    {
        return FVM_OK;
    }
    result = fvm_stage_get_frame_rate(context, &stage_rate);
    if (result != FVM_OK)
    {
        return result;
    }
    scaled = stage_rate * options->percent / FVM_DESKTOP_PERCENT_UNIT;
    updated = FVM_DESKTOP_MILLISECONDS / (scaled > FVM_DESKTOP_MAX_FPS ? FVM_DESKTOP_MAX_FPS : scaled);
    if (deadline)
    {
        *deadline += updated - *period;
    }
    *period = updated;
    return FVM_OK;
}


/* EN: Play borrowed binary input in this thread. Release only this player's VM and SDL state.
 * RU: Воспроизвести заимствованные байты в текущем потоке. Освободить ресурсы ВМ и SDL плеера. */
static int play_bytes(const FVM_DesktopOptions *options,
                      const char *path,
                      const void *bytes,
                      size_t length,
                      int *quit,
                      FVM_DesktopNavigation *navigation)
{
#include "playback_setup.inc"
#include "playback_loop.inc"
#include "playback_tail.inc"
#include "playback_cleanup.inc"
}
