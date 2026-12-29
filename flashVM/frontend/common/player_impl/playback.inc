/* Copyright (c) 2026 bhgv
 * EN: Shared player playback implementation; included in owner-thread dependency order.
 * RU: Shared player playback; подключается в порядке owner-thread зависимостей.
 */
#include "flashvm/stage.h"
#include "flashvm/player9.h"
#include "flashvm/stage_video.h"
#ifdef FVM_DESKTOP_GAME_INPUT
#include "../../../src/multimedia/input/sdl_game_input.h"
#endif

#define FVM_DESKTOP_STAGE_VIDEO_SWF_MIN 11U /* EN: Project FP10.2 gate. RU: Допуск FP10.2. */
#define FVM_DESKTOP_STAGE_VIDEO_PLANES 1U /* EN: CPU plane, not hardware. RU: CPU-плоскость, не HW. */


#include "device_font.inc"


/* EN: Forward admitted plain-text clipboard writes to the SDL owner.
 * RU: Передать разрешённую запись простого текста владельцу SDL. */
static FVM_Result desktop_player9_system(FVM_Context *context, FVM_Player9Operation operation,
    size_t count, const FVM_Value *args, FVM_Value *out, void *userdata)
{
    (void)context;
    fvm_value_undefined(out);
    if (operation != FVM_PLAYER9_CLIPBOARD_TEXT)
    {
        return FVM_UNSUPPORTED;
    }
    if (count != 2 || args[1].type != FVM_VALUE_STRING)
    {
        return FVM_INVALID_ARGUMENT;
    }
    return fvm_desktop_window_copy_text((FVM_DesktopWindow *)userdata, args[1].string,
        fvm_value_string_size(args + 1)) ? FVM_OK : FVM_UNSUPPORTED;
}

#ifdef FVM_DESKTOP_V4L2_CAMERA
#include "../../linux/camera.h"
#define FVM_DESKTOP_CAMERA_WAIT_MS 16 /* Keep camera polling responsive between slow timeline ticks. */
#define FVM_DESKTOP_CAMERA_SWF_MIN 6U /* AS2 Camera is installed beginning with SWF 6. */
#endif
#ifdef FVM_DESKTOP_FILE_CHOOSER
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
