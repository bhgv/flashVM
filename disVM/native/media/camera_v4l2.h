/* Copyright (c) 2026 bhgv
 * EN: V4L2 provider using FlashVM's shared native camera device.
 * RU: Провайдер V4L2 на общем нативном устройстве камеры FlashVM.
 */
#ifndef DVM_MEDIA_CAMERA_V4L2_H
#define DVM_MEDIA_CAMERA_V4L2_H
#include "camera_tree.h"


/* EN: One device selection, owned by provider; initialize active to zero.
 * RU: Один выбранный источник у провайдера; active изначально нулевой. */
typedef struct DvmCameraV4l2
{
    const char *path; /* Borrowed explicit /dev/videoN path. */
    int active; /* Exclusive device admission, owner-only. */
} DvmCameraV4l2;

extern const DvmCameraDriver dvm_camera_v4l2; /* Driver for DvmCameraV4l2 state. */

#endif
