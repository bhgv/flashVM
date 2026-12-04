/* Copyright (c) 2026 bhgv
 * EN: Shared player playback implementation; included in owner-thread dependency order.
 * RU: Shared player playback; подключается в порядке owner-thread зависимостей.
 */


#include "device_font.inc"
#ifdef FVM_DESKTOP_V4L2_CAMERA
#include "../../linux/camera.h"
#define FVM_DESKTOP_CAMERA_WAIT_MS 16 /* Keep camera polling responsive between slow timeline ticks. */
#define FVM_DESKTOP_CAMERA_SWF_MIN 6U /* AS2 Camera is installed beginning with SWF 6. */
#endif
#ifdef FVM_DESKTOP_GTK_FILE_CHOOSER
#include "../../linux/file_chooser.h"
#endif

/* Play borrowed binary input. VM/SDL objects stay on this thread; source bytes are never freed. */
static int play_bytes(const FVM_DesktopOptions *options,
                      const char *path,
                      const void *bytes,
                      size_t length,
                      int *quit,
                      FVM_DesktopNavigation *navigation)
{
#include "playback_setup.inc"
#include "playback_loop.inc"
#include "playback_cleanup.inc"
}
