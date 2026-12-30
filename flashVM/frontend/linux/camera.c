/* Copyright (c) 2026 bhgv
 * EN: Standalone Linux camera owner adapter around the shared native device.
 * RU: Адаптер автономной камеры Linux вокруг общего нативного устройства.
 */
#include "camera.h"

#define FVM_V4L2_CAPTURE_WIDTH 640U /* Requested initial width in pixels. */
#define FVM_V4L2_CAPTURE_HEIGHT 480U /* Requested initial height in pixels. */


/* EN/RU: See camera.h. / См. camera.h. */
FVM_Result fvm_linux_camera_open(FVM_Context *context, const char *device, FVM_LinuxCamera **out)
{
    const FVM_AVM1CameraMode initial = {sizeof(FVM_AVM1CameraMode),
        FVM_V4L2_CAPTURE_WIDTH, FVM_V4L2_CAPTURE_HEIGHT, 0, 1};
    FVM_Result result = fvm_linux_camera_open_device(device, &initial, out);
    if (result == FVM_OK)
    {
        result = fvm_avm1_set_camera_source(context, device);
        if (result != FVM_OK)
        {
            fvm_linux_camera_close(*out);
            *out = NULL;
        }
    }
    return result;
}


/* EN/RU: See camera.h. / См. camera.h. */
FVM_Result fvm_linux_camera_poll(FVM_LinuxCamera *camera, FVM_Context *context)
{
    FVM_AVM1CameraMode mode;
    FVM_Result result;
    const FVM_MediaFrame *frame = NULL;
    if (!camera)
    {
        return FVM_OK;
    }
    mode.struct_size = sizeof(mode);
    result = fvm_avm1_camera_take_mode(context, &mode);
    if (result == FVM_OK)
    {
        result = fvm_linux_camera_change_mode(camera, &mode);
    }
    else if (result == FVM_NOT_FOUND)
    {
        result = FVM_OK;
    }
    if (result != FVM_OK)
    {
        return result;
    }
    result = fvm_linux_camera_read(camera, &frame);
    if (result == FVM_OK && frame)
    {
        result = fvm_avm1_camera_frame(context, frame);
    }
    return result;
}
