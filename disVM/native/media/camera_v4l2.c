/* Copyright (c) 2026 bhgv
 * EN: Adapt existing nonblocking V4L2 device and RGBA conversion to the DisVM tree.
 * RU: Адаптация прежнего неблокирующего V4L2 и преобразования RGBA к дереву DisVM.
 */
#define _POSIX_C_SOURCE 200809L
#include "camera_v4l2.h"
#include "camera_device.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define CAMERA_V4L2_POLL_NS 2000000L /* Two-ms wait between nonblocking dequeue attempts. */


/* EN: One capture handle contains the raw device and borrowed exclusive owner.
 * RU: Handle захвата содержит нативное устройство и заимствует владельца. */
typedef struct Capture
{
    DvmCameraV4l2 *provider; /* Borrowed selection until close. */
    FVM_LinuxCamera *device; /* Owned descriptor, mappings and decoded pixels. */
} Capture;


/* EN: Open only exact granted geometry; reject a driver-adjusted extent.
 * RU: Открыть только точные выданные размеры; отказать при изменении драйвером. */
static int open_camera(void *state, unsigned width, unsigned height, void **out)
{
    DvmCameraV4l2 *provider = state;
    if (!provider || provider->active || !fvm_linux_camera_path(provider->path))
    {
        return 0;
    }
    Capture *capture = calloc(1, sizeof(*capture));
    if (!capture)
    {
        return 0;
    }
    FVM_AVM1CameraMode mode = {sizeof(mode), width, height, 0, 1};
    if (fvm_linux_camera_open_device(provider->path, &mode, &capture->device) != FVM_OK ||
        !fvm_linux_camera_matches(capture->device, width, height))
    {
        fvm_linux_camera_close(capture->device);
        free(capture);
        return 0;
    }
    provider->active = 1;
    capture->provider = provider;
    *out = capture;
    return 1;
}


/* EN: Fill one exact frame or fail. Poll the nonblocking native reader with
 * cancellation checks; never read directly from the FlashVM player.
 * RU: Заполнить точный кадр либо отказать. Опросить неблокирующий reader с
 * проверкой отмены; не читать устройство из плеера FlashVM. */
static int recv_camera(void *handle, unsigned char *rgba, size_t size,
    DvmCameraCancel cancel, void *state)
{
    Capture *capture = handle;
    struct timespec delay = {0, CAMERA_V4L2_POLL_NS};
    while (!cancel || !cancel(state))
    {
        const FVM_MediaFrame *frame = NULL;
        if (fvm_linux_camera_read(capture->device, &frame) != FVM_OK)
        {
            return 0;
        }
        if (frame)
        {
            if (frame->size != size || (cancel && cancel(state)))
            {
                return 0;
            }
            memcpy(rgba, frame->data, size);
            return 1;
        }
        nanosleep(&delay, NULL);
    }
    return 0;
}


/* EN: Release raw device then permit another exclusive open.
 * RU: Освободить нативное устройство, затем разрешить новое открытие. */
static void close_camera(void *handle)
{
    Capture *capture = handle;
    fvm_linux_camera_close(capture->device);
    capture->provider->active = 0;
    free(capture);
}

const DvmCameraDriver dvm_camera_v4l2 = {open_camera, recv_camera, close_camera};
